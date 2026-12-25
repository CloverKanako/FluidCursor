#pragma once
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace fc::i18n {
using Catalog=std::map<std::wstring,std::wstring,std::less<>>;
inline bool ValidLocaleId(std::wstring_view id) {
    if(id.empty()||id.size()>35||id.front()==L'-'||id.back()==L'-') return false;
    bool hyphen=false;
    for(wchar_t c:id) {
        if(c==L'-') { if(hyphen) return false; hyphen=true; }
        else { if(!((c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z')||(c>=L'0'&&c<=L'9'))) return false; hyphen=false; }
    }
    return true;
}
inline std::wstring Lower(std::wstring_view in) {
    std::wstring out(in); for(auto& c:out) if(c>=L'A'&&c<=L'Z') c+=L'a'-L'A'; return out;
}
inline std::wstring MatchLanguage(const std::vector<std::wstring>& ids,std::wstring_view req) {
    auto lo=Lower(req);
    for(const auto& id:ids) if(Lower(id)==lo) return id;
    const auto base=lo.substr(0,lo.find(L'-'));
    for(const auto& id:ids) if(Lower(id)==base) return id;
    for(const auto& id:ids) if(Lower(id).starts_with(base+L"-")) return id;
    return L"en";
}
inline bool ParseCatalog(std::wstring_view src,Catalog& out) {
    Catalog tmp; size_t i=0;
    auto ws=[&](){while(i<src.size()&&(src[i]==L' '||src[i]==L'\t'||src[i]==L'\r'||src[i]==L'\n')) ++i;};
    auto token=[&](wchar_t c){ws();if(i<src.size()&&src[i]==c){++i;return true;}return false;};
    auto quoted=[&](std::wstring& s)->bool{
        if(!token(L'"'))return false;
        while(i<src.size()) {
            wchar_t c=src[i++];
            if(c==L'"')return true;
            if(c<32)return false;
            if(c==L'\\') {
                if(i==src.size()) return false;
                c=src[i++];
                switch(c) {
                case L'"':case L'\\':case L'/':break;
                case L'n':c=L'\n';break;case L'r':c=L'\r';break;case L't':c=L'\t';break;
                case L'b':c=L'\b';break;case L'f':c=L'\f';break;
                case L'u': {
                    if(i+4>src.size())return false;
                    unsigned n=0;
                    for(int j=0;j<4;++j){wchar_t d=src[i++];int v=d>=L'0'&&d<=L'9'?d-L'0':d>=L'a'&&d<=L'f'?d-L'a'+10:d>=L'A'&&d<=L'F'?d-L'A'+10:-1;if(v<0)return false;n=n*16+v;}
                    if(!n)return false;c=static_cast<wchar_t>(n);break;
                }
                default:return false;
                }
            }
            s+=c;
            if(s.size()>8192)return false;
        }
        return false;
    };
    if(!token(L'{'))return false;
    ws();
    if(!token(L'}')) {
        while(true){
            std::wstring k,v;
            if(!quoted(k)||k.empty()||!token(L':')||!quoted(v)||!tmp.emplace(std::move(k),std::move(v)).second||tmp.size()>4096)return false;
            if(token(L'}'))break;
            if(!token(L','))return false;
        }
    }
    ws();if(i!=src.size())return false;
    out=std::move(tmp);return true;
}
inline bool SafeFormat(std::wstring_view source,std::wstring_view value) {
    // Only the two translated integer format labels in SettingsUI are printf formats.
    if(source.find(L"%d")==std::wstring_view::npos)return true;
    if(value.size()>24)return false;
    size_t pos=value.find(L'%');
    return pos!=std::wstring_view::npos&&value.substr(pos,2)==L"%d"&&value.find(L'%',pos+2)==std::wstring_view::npos;
}
inline std::wstring Utf8(std::string_view str) {
    if(str.starts_with("\xef\xbb\xbf"))str.remove_prefix(3);
    if(str.empty()||str.size()>4*1024*1024)return {};
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,str.data(),static_cast<int>(str.size()),nullptr,0);
    if(n<=0)return {};
    std::wstring out(n,L'\0');
    if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,str.data(),static_cast<int>(str.size()),out.data(),n)!=n)return {};
    return out;
}
inline std::map<std::wstring,Catalog> catalogs;
inline std::vector<std::wstring> languages{L"en"};
inline std::atomic<const Catalog*> current{nullptr};
inline std::wstring SystemLocale() {
    wchar_t buffer[LOCALE_NAME_MAX_LENGTH]{};
    if(LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(),SORT_DEFAULT),buffer,LOCALE_NAME_MAX_LENGTH,0))return buffer;
    return L"en";
}
// Resource catalogs travel with a single-file installation. JSON files beside
// the executable can still add languages or override individual translations.
inline void AddCatalog(std::wstring id, Catalog cat) {
    if (!ValidLocaleId(id) || Lower(id) == L"auto" || cat.empty()) return;
    auto existing = std::find_if(languages.begin(), languages.end(),
        [&](const auto& language) { return Lower(language) == Lower(id); });
    if (existing == languages.end()) {
        languages.push_back(id);
    } else {
        id = *existing;
    }
    auto& target = catalogs[id];
    for (auto& [key, value] : cat) {
        if (!value.empty() && SafeFormat(key, value))
            target.insert_or_assign(key, std::move(value));
    }
}
inline BOOL CALLBACK LoadEmbeddedCatalog(HMODULE module, LPCWSTR type, LPWSTR name, LONG_PTR) {
    if (IS_INTRESOURCE(name)) return TRUE;
    HRSRC resource = FindResourceW(module, name, type);
    if (!resource) return TRUE;
    DWORD size = SizeofResource(module, resource);
    if (size == 0 || size > 4 * 1024 * 1024) return TRUE;
    HGLOBAL data = LoadResource(module, resource);
    auto bytes = static_cast<const char*>(LockResource(data));
    if (!bytes) return TRUE;
    std::wstring id(name);
    if (!id.starts_with(L"LOCALE_")) return TRUE;
    id.erase(0, 7);
    std::replace(id.begin(), id.end(), L'_', L'-');
    Catalog cat;
    if (ParseCatalog(Utf8(std::string_view(bytes, size)), cat))
        AddCatalog(Lower(id), std::move(cat));
    return TRUE;
}
inline void Init(const std::filesystem::path& directory) {
    // Called once before any UI/worker threads are started. Maps remain immutable afterwards.
    EnumResourceNamesW(GetModuleHandleW(nullptr), L"FC_LOCALE", LoadEmbeddedCatalog, 0);
    if (!directory.empty()) {
        std::error_code ec;
        for (std::filesystem::directory_iterator it(directory, ec), end; !ec && it != end; it.increment(ec)) {
            const auto& file = *it;
            std::error_code fileError;
            if (!file.is_regular_file(fileError) || file.path().extension() != L".json") continue;
            auto id = file.path().stem().wstring();
            if (!ValidLocaleId(id) || file.file_size(fileError) > 4 * 1024 * 1024 || fileError) continue;
            std::ifstream input(file.path(), std::ios::binary);
            std::string bytes((std::istreambuf_iterator<char>(input)), {});
            Catalog cat;
            if (ParseCatalog(Utf8(bytes), cat)) AddCatalog(std::move(id), std::move(cat));
        }
    }
    std::sort(languages.begin(), languages.end());
}
inline std::wstring LanguageName(const std::wstring& id) {
    const auto c=catalogs.find(MatchLanguage(languages, id));
    if(c!=catalogs.end()) {
        auto n=c->second.find(L"__name");if(n!=c->second.end()&&!n->second.empty())return n->second;
    }
    return id==L"en"?L"English":id;
}
inline void Select(std::string_view setting) {
    std::wstring id(setting.begin(),setting.end());
    if(id==L"auto"||id.empty())id=MatchLanguage(languages,SystemLocale());
    else if(!ValidLocaleId(id))id=L"en";
    else id=MatchLanguage(languages,id);
    auto c=catalogs.find(id);
    current.store(c==catalogs.end()?nullptr:&c->second,std::memory_order_release);
}
inline const wchar_t* Tr(const wchar_t* source) {
    auto cat=current.load(std::memory_order_acquire);
    if(cat){auto i=cat->find(source);if(i!=cat->end()&&!i->second.empty()&&SafeFormat(source,i->second))return i->second.c_str();}
    return source;
}
} // namespace fc::i18n
