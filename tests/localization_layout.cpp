#include "../src/localization.h"
#include "../src/settings_ui.h"

#include <algorithm>
#include <cstdio>
#include <utility>
#include <vector>

namespace fc {
struct SettingsLayoutTest {
    static int Run(bool embeddedOnly, bool negativeControl) {
        i18n::Init(embeddedOnly ? std::filesystem::path{} : std::filesystem::path(L"locales"));
        if (i18n::languages.size() < 8) return 1;
        if (negativeControl) i18n::AddCatalog(L"de", {{L"Language", std::wstring(700,L'W')}});

        HDC screen = GetDC(nullptr);
        HDC dc = CreateCompatibleDC(screen);
        HBITMAP bitmap = CreateCompatibleBitmap(screen, 1600, 1400);
        if (!dc || !bitmap) {
            if (bitmap) DeleteObject(bitmap);
            if (dc) DeleteDC(dc);
            if (screen) ReleaseDC(nullptr, screen);
            return 1;
        }
        auto old = SelectObject(dc, bitmap);
        SettingsUI ui;
        int cases = 0, checks = 0, failures = 0;
        for (const auto& id : i18n::languages) {
            std::string lang;
            for (auto c : id) lang.push_back(static_cast<char>(c));
            i18n::Select(lang);
            for (UINT dpi : {96u, 120u, 144u, 192u}) {
                ui.dpi_ = dpi;
                for (int state = 0; state < 6; ++state) {
                    ui.currentCfg_.ApplyPreset(static_cast<ThemePreset>(state));
                    ui.currentCfg_.language = state % 2 ? "auto" : lang;
                    ui.currentCfg_.gpuAcceleration = state % 3 != 0;
                    ui.currentCfg_.cpuRendering = state % 3 == 1;
                    ui.currentUIAccess_ = state % 2 != 0;
                    ui.currentEnabled_ = state % 2 == 0;
                    ui.currentAutoStart_ = state % 2 != 0;
                    for (int tab = 0; tab < 3; ++tab) {
                        ui.activeTab_ = tab;
                        ui.RebuildLayout();
                        const int width = ui.S(740), height = ui.S(620);
                        std::vector<std::pair<SettingsUI::TextBounds, std::wstring>> seen;
                        ui.PaintCanvas(dc, width, height, [&](std::wstring_view label,
                                         SettingsUI::TextBounds bounds, bool fits) {
                            ++checks;
                            if (!fits || bounds.x < -1 || bounds.y < -1 ||
                                bounds.x + bounds.width > width + 1 ||
                                bounds.y + bounds.height > height + 1) {
                                ++failures;
                                std::fwprintf(stderr, L"Text does not fit: %ls, DPI %u, tab %d: %.*ls\n",
                                              id.c_str(), dpi, tab, static_cast<int>(label.size()), label.data());
                            }
                            for (const auto& [other, otherLabel] : seen) {
                                const float overlapW = std::min(bounds.x + bounds.width, other.x + other.width) -
                                    std::max(bounds.x, other.x);
                                const float overlapH = std::min(bounds.y + bounds.height, other.y + other.height) -
                                    std::max(bounds.y, other.y);
                                if (overlapW > 2 && overlapH > 2) {
                                    ++failures;
                                    std::fwprintf(stderr, L"Overlap: %ls, DPI %u, tab %d: %ls / %.*ls\n",
                                                  id.c_str(), dpi, tab, otherLabel.c_str(),
                                                  static_cast<int>(label.size()), label.data());
                                }
                            }
                            seen.emplace_back(bounds, std::wstring(label));
                        });
                        ++cases;
                    }
                }
            }
        }
        SelectObject(dc, old);
        DeleteObject(bitmap);
        DeleteDC(dc);
        ReleaseDC(nullptr, screen);
        std::printf("Layout: %d views, %d text checks, %d failures\n", cases, checks, failures);
        return cases > 0 && checks > 0 && !failures ? 0 : 1;
    }
};
}

int main(int argc, char** argv) {
    const std::string_view mode = argc > 1 ? argv[1] : "";
    return fc::SettingsLayoutTest::Run(mode == "--embedded-only", mode == "--negative-control");
}
