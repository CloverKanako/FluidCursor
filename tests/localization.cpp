#include "../src/localization.h"
#include <iostream>
using namespace fc::i18n;
#define CHECK(b) do { if (!(b)) { std::cerr << "Failed: " << #b << "\n"; return 1; } } while (0)
int main(int argc, char** argv) {
    Catalog cat;
    CHECK(ParseCatalog(L"{\"__name\":\"Deutsch\",\"Settings\":\"Einstellungen\",\"A\":\"a\\nb\\t\\u00e4\"}",cat));
    CHECK(cat.at(L"A")==L"a\nb\tä");
    CHECK(!ParseCatalog(L"{\"A\":\"bad\\q\"}",cat));
    CHECK(!ParseCatalog(L"{\"A\":\"bad\",}",cat));
    CHECK(!ParseCatalog(L"{\"A\":\"x\",\"A\":\"y\"}",cat));
    CHECK(!ParseCatalog(L"{\"A\":\"x\"} extra",cat));
    CHECK(MatchLanguage({L"en",L"de",L"zh-CN",L"ru"},L"de-DE")==L"de");
    CHECK(MatchLanguage({L"en",L"de",L"zh-CN",L"ru"},L"zh-CN")==L"zh-CN");
    CHECK(MatchLanguage({L"en",L"de",L"zh-CN",L"ru"},L"fr-FR")==L"en");
    CHECK(SafeFormat(L"%d sec",L"%d Sek."));
    CHECK(!SafeFormat(L"%d sec",L"%s sec"));
    CHECK(!SafeFormat(L"%d sec",L"%n"));
    CHECK(!SafeFormat(L"%d sec",L"%d %d"));
    CHECK(ValidLocaleId(L"zh-CN") && !ValidLocaleId(L"..\\evil"));
    CHECK(std::wstring(Tr(L"Missing key"))==L"Missing key");
    Init(argc > 1 && std::string_view(argv[1]) == "--embedded-only" ? std::filesystem::path{} : std::filesystem::path(L"locales"));
    CHECK(languages.size() >= 8);
    Select("fr-FR"); CHECK(std::wstring(Tr(L"Language"))==L"Langue");
    Select("es-ES"); CHECK(std::wstring(Tr(L"Language"))==L"Idioma");
    Select("it-IT"); CHECK(std::wstring(Tr(L"Language"))==L"Lingua");
    Select("pt-BR"); CHECK(std::wstring(Tr(L"Language"))==L"Idioma");
    Select("de"); CHECK(std::wstring(Tr(L"Language"))==L"Sprache");
    Select("ru"); CHECK(std::wstring(Tr(L"Language"))!=L"Language");
    Select("zh-CN"); CHECK(std::wstring(Tr(L"Language"))!=L"Language");
    Select("en"); CHECK(std::wstring(Tr(L"Language"))==L"Language");
    Select("not-available"); CHECK(std::wstring(Tr(L"Language"))==L"Language");
    CHECK(std::wstring(Tr(L"Missing key"))==L"Missing key");
    CHECK(LanguageName(L"zh-CN") == LanguageName(L"zh-cn"));
    // The disk files use this same routine for extending/overriding resource catalogs.
    const auto languageCount = languages.size();
    AddCatalog(L"DE", {{L"Language", L"Test override"}, {L"%d sec", L"%n"}});
    CHECK(languages.size() == languageCount);
    Select("de");
    CHECK(std::wstring(Tr(L"Language")) == L"Test override");
    CHECK(std::wstring(Tr(L" Settings")) == L" Einstellungen");
    CHECK(std::wstring(Tr(L"%d sec")).find(L"%d") != std::wstring::npos);
    AddCatalog(L"auto", {{L"Language", L"Invalid language"}});
    CHECK(languages.size() == languageCount);
    AddCatalog(L"xx-Test", {{L"__name", L"Example"}, {L"Language", L"Example language"}});
    Select("xx-Test");
    CHECK(std::wstring(Tr(L"Language")) == L"Example language");
    CHECK(std::wstring(Tr(L"Settings")) == L"Settings");
    std::cout << "Localization tests passed\n";
}