#include "localization.h"
#include "tray_ui.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace fc {

namespace {

constexpr wchar_t kRunRegPath[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kRunValueName[] = L"FluidCursor";

} // namespace

TrayUI::TrayUI() = default;

TrayUI::~TrayUI() {
    Shutdown();
}

HICON TrayUI::CreateDynamicTrayIcon() {
    const int W = 32, H = 32;
    BITMAPV5HEADER bi{};
    bi.bV5Size = sizeof(bi);
    bi.bV5Width = W;
    bi.bV5Height = -H;
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask   = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask  = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    HDC hdc = GetDC(nullptr);
    void* bits = nullptr;
    HBITMAP colorBmp = CreateDIBSection(hdc, reinterpret_cast<BITMAPINFO*>(&bi), DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, hdc);
    if (!colorBmp || !bits) return LoadIconW(nullptr, IDI_APPLICATION);

    auto* px = static_cast<uint32_t*>(bits);
    std::memset(px, 0, W * H * sizeof(uint32_t));

    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            float fx = static_cast<float>(x) + 0.5f;
            float fy = static_cast<float>(y) + 0.5f;
            float dx = fx - 16.0f;
            float dy = fy - 16.0f;
            float distC = std::hypot(dx, dy);

            float r = 0, g = 0, b = 0, a = 0;

            if (distC < 15.2f) {
                float edge = std::clamp(15.2f - distC, 0.0f, 1.0f);
                r = 0.12f; g = 0.16f; b = 0.24f; a = 0.92f * edge;
                float rim = std::exp(-std::abs(distC - 14.0f) * 1.4f);
                r += 0.26f * rim;
                g += 0.58f * rim;
                b += 0.96f * rim;
            }

            float bestTrail = 0.0f;
            for (int s = 0; s < 16; ++s) {
                float t = static_cast<float>(s) / 15.0f;
                float tx = 11.0f + t * 14.5f;
                float ty = 11.0f + t * 12.0f + std::sin(t * 3.14159f) * 3.5f;
                float rad = 3.2f * std::pow(1.0f - t, 1.15f);
                float d = std::hypot(fx - tx, fy - ty) - rad;
                float cov = std::clamp(1.0f - (d + 0.5f), 0.0f, 1.0f);
                bestTrail = std::max(bestTrail, cov * (1.0f - t) * 0.78f);
            }
            if (bestTrail > 0.0f) {
                r = r * (1.0f - bestTrail) + 0.52f * bestTrail;
                g = g * (1.0f - bestTrail) + 0.80f * bestTrail;
                b = b * (1.0f - bestTrail) + 1.00f * bestTrail;
                a = std::max(a, bestTrail);
            }

            float angle = -2.15f;
            float ca = std::cos(angle), sa = std::sin(angle);
            float rx = fx - 9.0f;
            float ry = fy - 8.0f;
            float lx = rx * ca + ry * sa;
            float ly = -rx * sa + ry * ca;
            float halfW = std::clamp((-lx) * 0.48f, 0.0f, 6.2f);
            float dDart = 10.0f;
            if (lx <= 1.2f && lx >= -13.0f) {
                float dSide = std::abs(ly) - halfW;
                float dBack = -lx - 11.5f;
                float dFront = lx;
                dDart = std::max(dSide, std::max(dBack, dFront)) - 1.2f;
                float dNotch = std::hypot(lx + 14.2f, ly) - 4.4f;
                dDart = std::max(dDart, -dNotch);
            }
            float dartCov = std::clamp(0.6f - dDart, 0.0f, 1.0f);
            if (dartCov > 0.0f) {
                r = r * (1.0f - dartCov) + 0.96f * dartCov;
                g = g * (1.0f - dartCov) + 0.98f * dartCov;
                b = b * (1.0f - dartCov) + 1.00f * dartCov;
                a = std::max(a, dartCov);
            }

            uint8_t ub = static_cast<uint8_t>(std::clamp(b * 255.0f, 0.0f, 255.0f));
            uint8_t ug = static_cast<uint8_t>(std::clamp(g * 255.0f, 0.0f, 255.0f));
            uint8_t ur = static_cast<uint8_t>(std::clamp(r * 255.0f, 0.0f, 255.0f));
            uint8_t ua = static_cast<uint8_t>(std::clamp(a * 255.0f, 0.0f, 255.0f));
            px[y * W + x] = (static_cast<uint32_t>(ua) << 24) |
                            (static_cast<uint32_t>(ur) << 16) |
                            (static_cast<uint32_t>(ug) << 8) |
                            static_cast<uint32_t>(ub);
        }
    }

    HBITMAP maskBmp = CreateBitmap(W, H, 1, 1, nullptr);
    ICONINFO ii{};
    ii.fIcon = TRUE;
    ii.hbmColor = colorBmp;
    ii.hbmMask = maskBmp;
    HICON icon = CreateIconIndirect(&ii);
    DeleteObject(colorBmp);
    DeleteObject(maskBmp);
    return icon ? icon : LoadIconW(nullptr, IDI_APPLICATION);
}

bool TrayUI::Initialize(HWND hostHwnd, bool visible) {
    hostHwnd_ = hostHwnd;
    if (!icon_) {
        icon_ = CreateDynamicTrayIcon();
    }
    std::memset(&nid_, 0, sizeof(nid_));
    nid_.cbSize = sizeof(nid_);
    nid_.hWnd = hostHwnd_;
    nid_.uID = 1;
    nid_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid_.uCallbackMessage = WM_TRAY_ICON;
    nid_.hIcon = icon_;
    std::wstring initTip = std::wstring(L"FluidCursor v") + kAppVersionW + fc::i18n::Tr(L" - Double-click for settings / right-click for menu");
    wcsncpy_s(nid_.szTip, initTip.c_str(), _TRUNCATE);

    if (visible) {
        added_ = Shell_NotifyIconW(NIM_ADD, &nid_) != FALSE;
        return added_;
    }
    added_ = false;
    return true;
}

void TrayUI::SetVisible(bool visible, bool enabled, ThemePreset preset) {
    if (!hostHwnd_) return;
    if (visible && !added_) {
        nid_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
        nid_.hIcon = icon_;
        added_ = Shell_NotifyIconW(NIM_ADD, &nid_) != FALSE;
        if (added_) {
            UpdateTooltip(enabled, preset);
        }
    } else if (!visible && added_) {
        Shell_NotifyIconW(NIM_DELETE, &nid_);
        added_ = false;
    }
}

void TrayUI::Shutdown() {
    if (added_) {
        Shell_NotifyIconW(NIM_DELETE, &nid_);
        added_ = false;
    }
    if (icon_) {
        DestroyIcon(icon_);
        icon_ = nullptr;
    }
    hostHwnd_ = nullptr;
}

void TrayUI::UpdateTooltip(bool enabled, ThemePreset preset) {
    if (!added_) return;
    std::wstring tip = std::wstring(L"FluidCursor v") + kAppVersionW + L" - ";
    tip += enabled ? PresetDisplayName(preset) : fc::i18n::Tr(L"Paused");
    wcsncpy_s(nid_.szTip, tip.c_str(), _TRUNCATE);
    nid_.uFlags = NIF_TIP;
    Shell_NotifyIconW(NIM_MODIFY, &nid_);
}

void TrayUI::ShowContextMenu(
    HWND hostHwnd,
    bool enabled,
    const AppConfig& cfg,
    bool uiAccessActive,
    const std::function<void(bool)>& onMenuOpenState) {

    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    AppendMenuW(menu, MF_STRING, CMD_OPEN_SETTINGS, fc::i18n::Tr(L"Open Settings...\tCtrl+Alt+S"));
    SetMenuDefaultItem(menu, CMD_OPEN_SETTINGS, FALSE);
    AppendMenuW(menu, MF_STRING | (enabled ? MF_CHECKED : 0),
                CMD_TOGGLE_ENABLE, fc::i18n::Tr(L"Dynamic cursor effects\tCtrl+Alt+M"));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

    const ThemePreset activePreset = cfg.DetectMatchingPreset();
    HMENU themeMenu = CreatePopupMenu();
    AppendMenuW(themeMenu, MF_STRING | (activePreset == ThemePreset::Skydive ? MF_CHECKED : 0),
                CMD_PRESET_SKYDIVE, fc::i18n::Tr(L"Ice Blue (full effects)"));
    AppendMenuW(themeMenu, MF_STRING | (activePreset == ThemePreset::Mist ? MF_CHECKED : 0),
                CMD_PRESET_MIST, fc::i18n::Tr(L"Minimal Silver (clean comet)"));
    AppendMenuW(themeMenu, MF_STRING | (activePreset == ThemePreset::Pure ? MF_CHECKED : 0),
                CMD_PRESET_PURE, fc::i18n::Tr(L"Neon Fluid (iridescent paper plane)"));
    AppendMenuW(themeMenu, MF_STRING | (activePreset == ThemePreset::Obsidian ? MF_CHECKED : 0),
                CMD_PRESET_OBSIDIAN, fc::i18n::Tr(L"Obsidian Contrast (light office)"));
    AppendMenuW(themeMenu, MF_STRING | (activePreset == ThemePreset::Invert ? MF_CHECKED : 0),
                CMD_PRESET_INVERT, fc::i18n::Tr(L"Adaptive B/W (universal)"));
    AppendMenuW(themeMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(themeMenu, MF_STRING | (activePreset == ThemePreset::Custom ? MF_CHECKED : 0),
                CMD_PRESET_CUSTOM, fc::i18n::Tr(L"Custom"));
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(themeMenu), fc::i18n::Tr(L"Visual presets"));

    HMENU styleMenu = CreatePopupMenu();
    AppendMenuW(styleMenu, MF_STRING | (cfg.cursorStyle == CursorStyle::Skydive ? MF_CHECKED : 0),
                CMD_STYLE_SKYDIVE, fc::i18n::Tr(L"Skydive Rounded Arrow"));
    AppendMenuW(styleMenu, MF_STRING | (cfg.cursorStyle == CursorStyle::Classic ? MF_CHECKED : 0),
                CMD_STYLE_CLASSIC, fc::i18n::Tr(L"Classic Arrow"));
    AppendMenuW(styleMenu, MF_STRING | (cfg.cursorStyle == CursorStyle::Osu ? MF_CHECKED : 0),
                CMD_STYLE_OSU, fc::i18n::Tr(L"osu! Ring"));
    AppendMenuW(styleMenu, MF_STRING | (cfg.cursorStyle == CursorStyle::Dot ? MF_CHECKED : 0),
                CMD_STYLE_DOT, fc::i18n::Tr(L"Minimal Dot"));
    AppendMenuW(styleMenu, MF_STRING | (cfg.cursorStyle == CursorStyle::PaperPlane ? MF_CHECKED : 0),
                CMD_STYLE_PAPERPLANE, fc::i18n::Tr(L"Paper Plane"));
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(styleMenu), fc::i18n::Tr(L"Pointer style"));

    HMENU trailMenu = CreatePopupMenu();
    AppendMenuW(trailMenu, MF_STRING | (cfg.trailStyle == TrailStyle::Comet ? MF_CHECKED : 0),
                CMD_TRAIL_COMET, fc::i18n::Tr(L"Liquid Comet (default)"));
    AppendMenuW(trailMenu, MF_STRING | (cfg.trailStyle == TrailStyle::Neon ? MF_CHECKED : 0),
                CMD_TRAIL_NEON, fc::i18n::Tr(L"Neon Ribbon"));
    AppendMenuW(trailMenu, MF_STRING | (cfg.trailStyle == TrailStyle::Beads ? MF_CHECKED : 0),
                CMD_TRAIL_BEADS, fc::i18n::Tr(L"osu! Bead Trail"));
    AppendMenuW(trailMenu, MF_STRING | (cfg.trailStyle == TrailStyle::Minimal ? MF_CHECKED : 0),
                CMD_TRAIL_MINIMAL, fc::i18n::Tr(L"Fine Line"));
    AppendMenuW(trailMenu, MF_STRING | (cfg.trailStyle == TrailStyle::Fluid ? MF_CHECKED : 0),
                CMD_TRAIL_FLUID, fc::i18n::Tr(L"Iridescent Fluid"));
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(trailMenu), fc::i18n::Tr(L"Trail style"));

    HMENU morphMenu = CreatePopupMenu();
    AppendMenuW(morphMenu, MF_STRING | (cfg.morphAnimation == MorphAnimStyle::Grow ? MF_CHECKED : 0),
                CMD_MORPH_GROW, fc::i18n::Tr(L"Stretch (keep orientation, default)"));
    AppendMenuW(morphMenu, MF_STRING | (cfg.morphAnimation == MorphAnimStyle::Spin ? MF_CHECKED : 0),
                CMD_MORPH_SPIN, fc::i18n::Tr(L"Arc Return (classic spin)"));
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(morphMenu), fc::i18n::Tr(L"Morph animation"));

    HMENU hideMenu = CreatePopupMenu();
    bool ahOff = (cfg.autoHideDelaySec < 0.5f);
    bool ah2   = (cfg.autoHideDelaySec >= 0.5f && cfg.autoHideDelaySec < 3.5f);
    bool ah5   = (cfg.autoHideDelaySec >= 3.5f && cfg.autoHideDelaySec < 7.5f);
    bool ah10  = (cfg.autoHideDelaySec >= 7.5f);
    AppendMenuW(hideMenu, MF_STRING | (ahOff ? MF_CHECKED : 0), CMD_AUTOHIDE_OFF, fc::i18n::Tr(L"Off (always visible)"));
    AppendMenuW(hideMenu, MF_STRING | (ah2 ? MF_CHECKED : 0),   CMD_AUTOHIDE_2S,  fc::i18n::Tr(L"Fade after 2 seconds"));
    AppendMenuW(hideMenu, MF_STRING | (ah5 ? MF_CHECKED : 0),   CMD_AUTOHIDE_5S,  fc::i18n::Tr(L"Fade after 5 seconds"));
    AppendMenuW(hideMenu, MF_STRING | (ah10 ? MF_CHECKED : 0),  CMD_AUTOHIDE_10S, fc::i18n::Tr(L"Fade after 10 seconds"));
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(hideMenu), fc::i18n::Tr(L"Idle auto-hide"));

    HMENU fxMenu = CreatePopupMenu();
    AppendMenuW(fxMenu, MF_STRING | (cfg.speedColors ? MF_CHECKED : 0),
                CMD_TOGGLE_SPEED_COLORS, fc::i18n::Tr(L"Speed colors"));
    AppendMenuW(fxMenu, MF_STRING | (cfg.slashEffect ? MF_CHECKED : 0),
                CMD_TOGGLE_SLASH_EFFECT, fc::i18n::Tr(L"Speed slash"));
    AppendMenuW(fxMenu, MF_STRING | (cfg.sparkParticles ? MF_CHECKED : 0),
                CMD_TOGGLE_SPARKS, fc::i18n::Tr(L"Spark particles"));
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(fxMenu), fc::i18n::Tr(L"Speed effects"));

    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

    AppendMenuW(menu, MF_STRING | (cfg.hardwareCursorMode ? MF_CHECKED : 0),
                CMD_TOGGLE_HARDWARE_CURSOR, fc::i18n::Tr(L"Hardware pointer (trail only)"));
    AppendMenuW(menu, MF_STRING | (cfg.autoHardwareCursorInRemote ? MF_CHECKED : 0),
                CMD_TOGGLE_AUTO_REMOTE_HW, fc::i18n::Tr(L"Auto hardware cursor (Parsec/RDP)"));
    AppendMenuW(menu, MF_STRING | (cfg.physicsMotionBlur ? MF_CHECKED : 0),
                CMD_TOGGLE_PHYSICS_BLUR, fc::i18n::Tr(L"Physical motion blur (per frame movement)"));
    AppendMenuW(menu, MF_STRING | (cfg.shakeToLocate ? MF_CHECKED : 0),
                CMD_TOGGLE_SHAKE_LOCATE, fc::i18n::Tr(L"Shake to locate"));
    AppendMenuW(menu, MF_STRING | (cfg.excludeFromCapture ? MF_CHECKED : 0),
                CMD_TOGGLE_EXCLUDE_CAPTURE, fc::i18n::Tr(L"Hide pointer in screenshots"));
    AppendMenuW(menu, MF_STRING | (cfg.clickPulse ? MF_CHECKED : 0),
                CMD_TOGGLE_CLICK_PULSE, fc::i18n::Tr(L"Click glow feedback"));
    AppendMenuW(menu, MF_STRING | (cfg.pauseInFullscreen ? MF_CHECKED : 0),
                CMD_TOGGLE_FULLSCREEN, fc::i18n::Tr(L"Pause in fullscreen (except browsers)"));
    AppendMenuW(menu, MF_STRING | (cfg.enableHotkeys ? MF_CHECKED : 0),
                CMD_TOGGLE_HOTKEYS, fc::i18n::Tr(L"Enable global hotkeys"));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

    AppendMenuW(menu, MF_STRING | (uiAccessActive ? MF_CHECKED : 0),
                CMD_INSTALL_UIACCESS,
                uiAccessActive ? fc::i18n::Tr(L"System UI overlay enabled (click to uninstall)...") : fc::i18n::Tr(L"Enable system UI overlay (Start/controls/IME)..."));
    AppendMenuW(menu, MF_STRING | (cfg.hideTrayIcon ? MF_CHECKED : 0),
                CMD_TOGGLE_HIDE_TRAY, fc::i18n::Tr(L"Hide tray icon (run exe to open settings)"));
    AppendMenuW(menu, MF_STRING, CMD_OPEN_CONFIG, fc::i18n::Tr(L"Edit config.json..."));
    AppendMenuW(menu, MF_STRING | (IsAutoStartEnabled() ? MF_CHECKED : 0),
                CMD_TOGGLE_AUTOSTART, fc::i18n::Tr(L"Start with Windows"));
    std::wstring updLabel = std::wstring(fc::i18n::Tr(L"Check updates (v")) + kAppVersionW + L")...";
    AppendMenuW(menu, MF_STRING, CMD_CHECK_UPDATES, updLabel.c_str());
    AppendMenuW(menu, MF_STRING, CMD_RESTORE_CURSOR, fc::i18n::Tr(L"Restore cursors"));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, CMD_EXIT, fc::i18n::Tr(L"Exit and restore native cursor"));

    POINT pt{};
    GetCursorPos(&pt);

    if (onMenuOpenState) onMenuOpenState(true);
    SetForegroundWindow(hostHwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hostHwnd, nullptr);
    PostMessageW(hostHwnd, WM_NULL, 0, 0);
    if (onMenuOpenState) onMenuOpenState(false);

    DestroyMenu(menu);
}

bool TrayUI::IsAutoStartEnabled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunRegPath, 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    DWORD type = 0;
    DWORD size = 0;
    bool exists = (RegQueryValueExW(hKey, kRunValueName, nullptr, &type, nullptr, &size) == ERROR_SUCCESS);
    RegCloseKey(hKey);
    return exists;
}

bool TrayUI::SetAutoStartEnabled(bool enable) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunRegPath, 0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS) {
        return false;
    }
    bool ok = false;
    if (enable) {
        wchar_t exePath[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        std::wstring val = L"\"";
        val += exePath;
        val += L"\"";
        ok = (RegSetValueExW(
                  hKey, kRunValueName, 0, REG_SZ,
                  reinterpret_cast<const BYTE*>(val.c_str()),
                  static_cast<DWORD>((val.size() + 1) * sizeof(wchar_t))) == ERROR_SUCCESS);
    } else {
        LSTATUS st = RegDeleteValueW(hKey, kRunValueName);
        ok = (st == ERROR_SUCCESS || st == ERROR_FILE_NOT_FOUND);
    }
    RegCloseKey(hKey);
    return ok;
}

} // namespace fc
