// ==WindhawkMod==
// @id              accent-colorizer
// @name            Accent Colorizer
// @description     Tints Win32 controls, Explorer selection, Windows 11 Explorer glyphs, the Windhawk UI, Ableton Live, the UAC dialog and system colors with the Windows accent color (port of krlvm's AccentColorizer)
// @version         1.7.0
// @author          Ported from krlvm/AccentColorizer
// @include         windhawk.exe
// @include         explorer.exe
// @include         VSCodium.exe
// @include         windhawk-ui.exe
// @include         Ableton Live*.exe
// @include         consent.exe
// @license         GPL-3.0
// @compilerOptions -luxtheme -ldwmapi -lwtsapi32 -lgdi32 -luser32 -lshell32 -luuid -ladvapi32
// ==/WindhawkMod==

// Based on AccentColorizer and AccentColorizer-E11 by krlvm (GPL-3.0):
// https://github.com/krlvm/AccentColorizer
// https://github.com/krlvm/AccentColorizer-E11

// ==WindhawkModReadme==
/*
# Accent Colorizer

Port of [AccentColorizer](https://github.com/krlvm/AccentColorizer) as a
Windhawk mod. It recolors the bitmaps of the current visual style (buttons,
checkboxes, Explorer selection, list views, tree views, menus, etc.) and a few
system colors so that their hue follows the Windows accent color.

It runs as a *tool mod*: a single background process launched by Windhawk.
The visual style bitmaps live in memory shared by every process, so no
injection into other programs is needed.

The colorization is re-applied when the accent color, the theme or the DPI
changes, and when the session is unlocked. Besides the original's list of
theme classes, the blue bitmaps of the Windows 11 dark mode Win32 controls
(the `DarkMode_DarkTheme` theme: buttons, edits, list views, etc.) are also
colorized.

When the mod is disabled, the original bitmaps and system colors are restored.
Programs that are already open may need to be restarted to repaint.

## Windows 11 File Explorer glyphs (AccentColorizer-E11)

Also includes [AccentColorizer-E11](https://github.com/krlvm/AccentColorizer-E11),
which recolors the blue SVG glyphs of the Windows 11 File Explorer (context
menu, "Send to", "Print", "Link", Spotlight, etc.).

The original program rewrote the SVG files in `C:\Windows\SystemApps`, which
required administrator rights and taking ownership of system files. This mod
leaves the system files untouched: inside `explorer.exe` it redirects the reads
of those SVG files to recolored copies stored in the mod's storage folder.

After changing the accent color, open a new File Explorer window (or restart
Explorer) to see the new glyph colors, since Explorer caches loaded images.

## Windhawk UI

The Windhawk interface uses the default Ant Design blue as its primary color
(buttons, switches, sliders, links, etc.). The mod replaces it with the accent
color in both parts of the interface:

- The Windhawk window (`windhawk-ui.exe`, a WebView2 app): a small script that
  recolors the blue shades is added to its WebView2 before the page loads.
- The mod editor (the `VSCodium.exe` that comes with Windhawk; other VSCodium
  installations are left alone): the reads of the side panel's script are
  redirected to a copy that uses the accent color.

Nothing under `Program Files` is modified. After enabling the mod or changing
the accent color, close and reopen the Windhawk window. The code editor itself
(status bar, editor) uses the VSCodium theme colors and isn't affected.

## The UAC dialog

The User Account Control dialog (`consent.exe`) runs as SYSTEM, so it uses
the default blue accent color instead of yours. The mod makes the accent color
functions it uses return the accent palette of the user signed in to the
session. If those colors can't be read, or high contrast is on, the dialog is
left as it is.

If the UAC dialog ever stops appearing or closes right away, turn off the
"Colorize the UAC dialog" setting or disable the mod in Windhawk.

## Ableton Live

When Ableton Live (`Ableton Live*.exe`) opens a theme file (`*.ask`), the
mod reads the theme's `ChosenDefault` value (its yellow/orange accent, such as
`#ffb901` in the light themes or `#ffad56` in the dark ones), replaces only
that exact value throughout the theme with the Windows accent color, and gives
Live a copy of it. The original files are never modified, and the theme's
other colors (clips, recording, meters, etc.) are left alone.

With the shade set to **Automatic**, the mod picks the shade of the Windows
accent palette closest to the base one that is readable (a contrast of at
least 4.5:1) with the text of the theme's active buttons
(`ControlOnForeground`), so that a dark accent doesn't make that text
unreadable in a light theme.

Live reads its theme when it starts: after changing the accent color, restart
Live, or switch to another theme in Preferences > Theme & Colors and back.

Unlike the original programs, settings come from this page instead of the
registry.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- colorizeSysColors: true
  $name: Colorize system colors
  $description: Highlight, hot-track, menu highlight and active caption colors
- colorizeMenus: true
  $name: Colorize menus
  $description: Classic (Win32) menu highlight and checkmarks
- colorizeProgressBar: false
  $name: Colorize progress bars
  $description: Progress bars and the Explorer address bar progress
- colorizeExplorerGlyphs: true
  $name: Colorize Windows 11 File Explorer glyphs
  $description: The blue SVG glyphs of the modern File Explorer (AccentColorizer-E11). Requires opening a new Explorer window to take effect
- colorizeWindhawkUi: true
  $name: Colorize the Windhawk UI
  $description: Buttons, switches, sliders and links of the Windhawk interface. Requires reopening the Windhawk UI to take effect
- colorizeUac: true
  $name: Colorize the UAC dialog
  $description: The buttons and links of the User Account Control dialog, which otherwise use the default blue. Takes effect the next time the dialog opens
- colorizeAbleton: true
  $name: Colorize Ableton Live
  $description: Replaces the yellow/orange accent of the active Ableton Live theme. Requires restarting Live (or switching themes) to take effect
- abletonShade: auto
  $name: Ableton Live accent shade
  $description: Which shade of the Windows accent palette Ableton Live uses. Automatic picks the one closest to the base that is readable with the text of the theme's active buttons
  $options:
  - auto: Automatic (best contrast)
  - light3: Light 3 (lightest)
  - light2: Light 2
  - light1: Light 1
  - base: Base (same as Windows)
  - dark1: Dark 1
  - dark2: Dark 2
  - dark3: Dark 3 (darkest)
- abletonExtraColors: ""
  $name: Ableton Live extra colors (optional)
  $description: Extra hex values, separated by commas (for example f1ac00,ffd100), that also become the accent color. Leave empty to change only the theme's main accent
*/
// ==/WindhawkModSettings==

// Hybrid tool mod: the dedicated process (windhawk.exe) colorizes the visual
// style, and the code in explorer.exe and in the Windhawk UI redirects the
// File Explorer glyphs and the Windhawk UI script.
#define WH_TOOL_MOD_HYBRID
#include <windhawk_tool_mod.h>

#include <dwmapi.h>
#include <sddl.h>
#include <shlobj.h>
#include <winternl.h>
#include <uxtheme.h>
#include <vssym32.h>
#include <wtsapi32.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cwctype>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

////////////////////////////////////////////////////////////////////////////////
// Settings

struct {
    bool colorizeSysColors;
    bool colorizeMenus;
    bool colorizeProgressBar;
    bool colorizeExplorerGlyphs;
    bool colorizeWindhawkUi;
    bool colorizeAbleton;
    bool colorizeUac;
} g_settings;

void LoadSettings() {
    g_settings.colorizeSysColors = Wh_GetIntSetting(L"colorizeSysColors");
    g_settings.colorizeMenus = Wh_GetIntSetting(L"colorizeMenus");
    g_settings.colorizeProgressBar = Wh_GetIntSetting(L"colorizeProgressBar");
    g_settings.colorizeExplorerGlyphs =
        Wh_GetIntSetting(L"colorizeExplorerGlyphs");
    g_settings.colorizeWindhawkUi = Wh_GetIntSetting(L"colorizeWindhawkUi");
    g_settings.colorizeAbleton = Wh_GetIntSetting(L"colorizeAbleton");
    g_settings.colorizeUac = Wh_GetIntSetting(L"colorizeUac");
}

////////////////////////////////////////////////////////////////////////////////
// Windows version

enum WINDOWSVERSION { WIN_VISTA, WIN_7, WIN_8, WIN_10 };
WINDOWSVERSION g_winver;

void DetectWindowsVersion() {
    using RtlGetVersion_t = LONG(WINAPI*)(PRTL_OSVERSIONINFOW);
    auto pRtlGetVersion = (RtlGetVersion_t)GetProcAddress(
        GetModuleHandle(L"ntdll.dll"), "RtlGetVersion");
    RTL_OSVERSIONINFOW vi{};
    vi.dwOSVersionInfoSize = sizeof(vi);
    if (!pRtlGetVersion || pRtlGetVersion(&vi) != 0) {
        g_winver = WIN_10;
        return;
    }
    if (vi.dwMajorVersion >= 10) {
        g_winver = WIN_10;
    } else if (vi.dwMajorVersion == 6 && vi.dwMinorVersion >= 2) {
        g_winver = WIN_8;
    } else if (vi.dwMajorVersion == 6 && vi.dwMinorVersion == 1) {
        g_winver = WIN_7;
    } else {
        g_winver = WIN_VISTA;
    }
}

////////////////////////////////////////////////////////////////////////////////
// Color helpers (https://stackoverflow.com/a/6930407)

struct rgb_t {
    double r, g, b;
};
struct hsv_t {
    double h, s, v;
};

hsv_t rgb2hsv(rgb_t in) {
    hsv_t out;
    double min = std::min({in.r, in.g, in.b});
    double max = std::max({in.r, in.g, in.b});
    double delta = max - min;

    out.v = max;
    if (delta < 0.00001 || max <= 0.0) {
        out.s = 0;
        out.h = 0;
        return out;
    }
    out.s = delta / max;
    if (in.r >= max) {
        out.h = (in.g - in.b) / delta;
    } else if (in.g >= max) {
        out.h = 2.0 + (in.b - in.r) / delta;
    } else {
        out.h = 4.0 + (in.r - in.g) / delta;
    }
    out.h *= 60.0;
    if (out.h < 0.0) {
        out.h += 360.0;
    }
    return out;
}

rgb_t hsv2rgb(hsv_t in) {
    if (in.s <= 0.0) {
        return {in.v, in.v, in.v};
    }
    double hh = in.h >= 360.0 ? 0.0 : in.h;
    hh /= 60.0;
    long i = (long)hh;
    double ff = hh - i;
    double p = in.v * (1.0 - in.s);
    double q = in.v * (1.0 - (in.s * ff));
    double t = in.v * (1.0 - (in.s * (1.0 - ff)));

    switch (i) {
        case 0:
            return {in.v, t, p};
        case 1:
            return {q, in.v, p};
        case 2:
            return {p, in.v, t};
        case 3:
            return {p, q, in.v};
        case 4:
            return {t, p, in.v};
        default:
            return {in.v, p, q};
    }
}

////////////////////////////////////////////////////////////////////////////////
// Immersive (Windows 10/11) accent colors, from undocumented uxtheme exports.
// Shared by the tool process and explorer.exe.

using GetImmersiveColorFromColorSetEx_t = DWORD(WINAPI*)(UINT dwImmersiveColorSet,
                                                         UINT dwImmersiveColorType,
                                                         BOOL bIgnoreHighContrast,
                                                         UINT dwHighContrastCacheMode);
using GetImmersiveColorTypeFromName_t = int(WINAPI*)(PCWSTR name);
using GetImmersiveUserColorSetPreference_t = int(WINAPI*)(BOOL bForceCheckRegistry,
                                                          BOOL bSkipCheckOnFail);

GetImmersiveColorFromColorSetEx_t pGetImmersiveColorFromColorSetEx;
GetImmersiveColorTypeFromName_t pGetImmersiveColorTypeFromName;
GetImmersiveUserColorSetPreference_t pGetImmersiveUserColorSetPreference;

bool LoadImmersiveColorFunctions() {
    HMODULE uxtheme = LoadLibraryEx(L"uxtheme.dll", nullptr,
                                    LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!uxtheme) {
        return false;
    }
    pGetImmersiveColorFromColorSetEx =
        (GetImmersiveColorFromColorSetEx_t)GetProcAddress(uxtheme,
                                                          MAKEINTRESOURCEA(95));
    pGetImmersiveColorTypeFromName =
        (GetImmersiveColorTypeFromName_t)GetProcAddress(uxtheme,
                                                        MAKEINTRESOURCEA(96));
    pGetImmersiveUserColorSetPreference =
        (GetImmersiveUserColorSetPreference_t)GetProcAddress(
            uxtheme, MAKEINTRESOURCEA(98));
    return pGetImmersiveColorFromColorSetEx &&
           pGetImmersiveColorTypeFromName &&
           pGetImmersiveUserColorSetPreference;
}

// Returns the color as 0x00RRGGBB.
DWORD GetImmersiveColor(PCWSTR name) {
    int colorSet = pGetImmersiveUserColorSetPreference(FALSE, FALSE);
    int colorType = pGetImmersiveColorTypeFromName(name);
    DWORD abgr =
        pGetImmersiveColorFromColorSetEx(colorSet, colorType, FALSE, 0);
    return ((abgr & 0xFF) << 16) | (abgr & 0xFF00) | ((abgr >> 16) & 0xFF);
}

////////////////////////////////////////////////////////////////////////////////
// Accent color

COLORREF g_dwAccent = 0;
bool g_accentValid = false;
double g_hsvAccentH = 0;

// Reads the Windows accent color, the same one the Explorer glyphs use
// (ImmersiveSystemAccent). The original AccentColorizer used the DWM
// colorization color, which can differ slightly; it's only a fallback here.
bool ReadAccentColor(COLORREF* accent) {
    // The registry value is always up to date, unlike values cached by
    // uxtheme in a long-running process. 0xAABBGGRR, like a COLORREF.
    DWORD value = 0;
    DWORD size = sizeof(value);
    if (RegGetValue(HKEY_CURRENT_USER,
                    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent",
                    L"AccentColorMenu", RRF_RT_REG_DWORD, nullptr, &value,
                    &size) == ERROR_SUCCESS) {
        *accent = value & 0xFFFFFF;
        return true;
    }

    if (pGetImmersiveColorFromColorSetEx || LoadImmersiveColorFunctions()) {
        DWORD rgb = GetImmersiveColor(L"ImmersiveSystemAccent");
        *accent = RGB((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
        return true;
    }

    DWORD dwColorization = 0;
    BOOL bOpaque;
    if (SUCCEEDED(DwmGetColorizationColor(&dwColorization, &bOpaque))) {
        // 0xAARRGGBB -> COLORREF (0x00BBGGRR).
        *accent = RGB((dwColorization >> 16) & 0xFF,
                      (dwColorization >> 8) & 0xFF, dwColorization & 0xFF);
        return true;
    }

    return false;
}

// Returns false if the accent color didn't change.
bool UpdateAccentColor() {
    COLORREF accent;
    if (!ReadAccentColor(&accent)) {
        return false;
    }

    if (g_accentValid && g_dwAccent == accent) {
        return false;
    }

    g_dwAccent = accent;
    g_accentValid = true;
    g_hsvAccentH = rgb2hsv({GetRValue(accent) / 255.0,
                            GetGValue(accent) / 255.0,
                            GetBValue(accent) / 255.0})
                       .h;

    Wh_Log(L"Accent color: #%02X%02X%02X, hue %.1f", GetRValue(accent),
           GetGValue(accent), GetBValue(accent), g_hsvAccentH);
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// System colors

constexpr int kSysElements[] = {
    COLOR_ACTIVECAPTION, COLOR_GRADIENTACTIVECAPTION, COLOR_HIGHLIGHT,
    COLOR_HOTLIGHT,      COLOR_MENUHILIGHT,
};
constexpr int kSysElementsCount = ARRAYSIZE(kSysElements);

COLORREF g_originalSysColors[kSysElementsCount];
bool g_originalSysColorsSaved = false;
bool g_sysColorsModified = false;

void CaptureOriginalSysColors() {
    for (int i = 0; i < kSysElementsCount; i++) {
        g_originalSysColors[i] = GetSysColor(kSysElements[i]);
    }
    g_originalSysColorsSaved = true;
}

void ModifySysColors() {
    if (!g_originalSysColorsSaved) {
        CaptureOriginalSysColors();
    }

    COLORREF newColors[kSysElementsCount];
    for (int i = 0; i < kSysElementsCount; i++) {
        COLORREF c = g_originalSysColors[i];
        hsv_t hsv = rgb2hsv({(double)GetRValue(c), (double)GetGValue(c),
                             (double)GetBValue(c)});
        hsv.h = g_hsvAccentH;
        rgb_t rgb = hsv2rgb(hsv);
        newColors[i] = RGB(lround(rgb.r), lround(rgb.g), lround(rgb.b));
    }

    SetSysColors(kSysElementsCount, kSysElements, newColors);
    g_sysColorsModified = true;
}

void RestoreSysColors() {
    if (g_sysColorsModified && g_originalSysColorsSaved) {
        SetSysColors(kSysElementsCount, kSysElements, g_originalSysColors);
    }
    g_sysColorsModified = false;
}

////////////////////////////////////////////////////////////////////////////////
// Visual style bitmaps
//
// GetThemeBitmap with GBF_DIRECT returns the bitmap that lives in the theme's
// shared memory section, so writing to it changes it for every process.
// Original pixels are kept so that the colorization is always computed from
// them (re-applying is idempotent) and can be undone when the mod unloads.

std::unordered_map<HBITMAP, std::vector<BYTE>> g_originalBitmaps;

// Returns the size in bytes of a 32-bit bitmap, or 0 if it isn't one.
LONG GetBitmapSize32(HBITMAP hbm) {
    BITMAP bm{};
    if (!GetObject(hbm, sizeof(bm), &bm) || bm.bmBitsPixel != 32) {
        return 0;
    }
    LONG size = bm.bmWidth * bm.bmHeight * 4;
    return size > 0 ? size : 0;
}

// Writes the original pixels with their hue replaced by the accent hue.
void RecolorBitmap(HBITMAP hbm, const std::vector<BYTE>& original) {
    LONG size = (LONG)original.size();
    std::vector<BYTE> bits = original;
    for (LONG i = 0; i < size; i += 4) {
        BYTE* p = &bits[i];  // BGRA
        hsv_t hsv = rgb2hsv({(double)p[2], (double)p[1], (double)p[0]});
        hsv.h = g_hsvAccentH;
        rgb_t rgb = hsv2rgb(hsv);
        p[2] = (BYTE)rgb.r;
        p[1] = (BYTE)rgb.g;
        p[0] = (BYTE)rgb.b;
    }

    SetBitmapBits(hbm, size, bits.data());
}

// Colorizes a bitmap found by scanning the theme, saving its original pixels
// the first time it's seen.
void ColorizeBitmap(HBITMAP hbm) {
    LONG size = GetBitmapSize32(hbm);
    if (!size) {
        return;
    }

    auto it = g_originalBitmaps.find(hbm);
    if (it == g_originalBitmaps.end()) {
        std::vector<BYTE> original(size);
        if (GetBitmapBits(hbm, size, original.data()) != size) {
            return;
        }
        it = g_originalBitmaps.emplace(hbm, std::move(original)).first;
    } else if ((LONG)it->second.size() != size) {
        return;
    }

    RecolorBitmap(hbm, it->second);
}

// Recolors only the bitmaps found by the last scan. Used when only the accent
// color changed, which avoids probing thousands of theme parts again.
void RecolorKnownBitmaps() {
    for (auto& [hbm, original] : g_originalBitmaps) {
        if (GetBitmapSize32(hbm) == (LONG)original.size()) {
            RecolorBitmap(hbm, original);
        }
    }
}

void RestoreBitmaps() {
    for (auto& [hbm, original] : g_originalBitmaps) {
        BITMAP bm{};
        if (GetObject(hbm, sizeof(bm), &bm) && bm.bmBitsPixel == 32 &&
            bm.bmWidth * bm.bmHeight * 4 == (LONG)original.size()) {
            SetBitmapBits(hbm, (LONG)original.size(), original.data());
        }
    }
    g_originalBitmaps.clear();
}

HTHEME g_hTheme = nullptr;

void SetCurrentTheme(LPCWSTR pszClassList) {
    if (g_hTheme) {
        CloseThemeData(g_hTheme);
    }
    g_hTheme = OpenThemeData(nullptr, pszClassList);
}

void ModifyStyle(int iPartId, int iStateId, int iPropId) {
    if (!g_hTheme) {
        return;
    }
    HBITMAP hBitmap = nullptr;
    if (SUCCEEDED(GetThemeBitmap(g_hTheme, iPartId, iStateId, iPropId,
                                 GBF_DIRECT, &hBitmap)) &&
        hBitmap) {
        ColorizeBitmap(hBitmap);
    }
}

// Whether the bitmap's saturated pixels are mostly blue, i.e. it uses the
// default Windows accent color rather than, say, a red error state.
bool IsMostlyBlue(HBITMAP hbm) {
    LONG size = GetBitmapSize32(hbm);
    if (!size) {
        return false;
    }
    std::vector<BYTE> bits(size);
    if (GetBitmapBits(hbm, size, bits.data()) != size) {
        return false;
    }

    // Average the hue as an angle, over opaque, saturated pixels.
    double sumX = 0, sumY = 0;
    int saturated = 0, opaque = 0;
    for (LONG i = 0; i < size; i += 4) {
        if (bits[i + 3] < 16) {
            continue;
        }
        opaque++;
        hsv_t hsv = rgb2hsv({(double)bits[i + 2], (double)bits[i + 1],
                             (double)bits[i]});
        if (hsv.s < 0.25) {
            continue;
        }
        double rad = hsv.h * 3.14159265358979 / 180.0;
        sumX += cos(rad);
        sumY += sin(rad);
        saturated++;
    }
    if (!opaque || saturated < opaque / 20 || saturated == 0) {
        return false;
    }
    double hue = atan2(sumY, sumX) * 180.0 / 3.14159265358979;
    if (hue < 0) {
        hue += 360.0;
    }
    return hue > 180.0 && hue < 240.0;
}

// Windows 11 dark mode Win32 controls (buttons, edits, list views, etc.) use
// the "DarkMode_DarkTheme" theme, which has bitmaps of its own. Unlike the
// classes above, they're only returned for a window with that theme set, so a
// hidden window is used. Only blue bitmaps are colorized, since the parts and
// states aren't documented. Not in the original AccentColorizer.
void ModifyDarkThemeStyles() {
    HWND hWnd = CreateWindowEx(0, L"STATIC", nullptr, 0, 0, 0, 0, 0, nullptr,
                               nullptr, nullptr, nullptr);
    if (!hWnd) {
        return;
    }

    if (SUCCEEDED(SetWindowTheme(hWnd, L"DarkMode_DarkTheme", nullptr))) {
        std::vector<LPCWSTR> classes = {L"Button",   L"Edit",    L"Header",
                                        L"ListView", L"ListBox", L"TreeView"};
        if (g_settings.colorizeProgressBar) {
            classes.push_back(L"Progress");
        }

        for (LPCWSTR cls : classes) {
            HTHEME hTheme = OpenThemeData(hWnd, cls);
            if (!hTheme) {
                continue;
            }
            for (int part = 1; part <= 10; part++) {
                for (int state = 0; state <= 16; state++) {
                    for (int prop : {(int)TMT_DIBDATA, 1, 3, 4, 5, 6, 7}) {
                        HBITMAP hBitmap = nullptr;
                        if (FAILED(GetThemeBitmap(hTheme, part, state, prop,
                                                  GBF_DIRECT, &hBitmap)) ||
                            !hBitmap) {
                            continue;
                        }
                        if (g_originalBitmaps.contains(hBitmap) ||
                            IsMostlyBlue(hBitmap)) {
                            ColorizeBitmap(hBitmap);
                        }
                    }
                }
            }
            CloseThemeData(hTheme);
        }
    }

    DestroyWindow(hWnd);
}

// Same list of classes/parts/states as the original AccentColorizer, plus the
// Windows 11 dark mode controls.
void ModifyStyles() {
    int i, j;

    auto parts = [](int from, int to, int state, int prop) {
        for (int p = from; p <= to; p++) {
            ModifyStyle(p, state, prop);
        }
    };
    auto cube = [](int iFrom, int iTo, int jFrom, int jTo, int kFrom,
                   int kTo) {
        for (int a = iFrom; a <= iTo; a++) {
            for (int b = jFrom; b <= jTo; b++) {
                for (int c = kFrom; c <= kTo; c++) {
                    ModifyStyle(a, b, c);
                }
            }
        }
    };

    SetCurrentTheme(VSCLASS_BUTTON);
    ModifyStyle(BP_PUSHBUTTON, 0, TMT_DIBDATA);
    for (j = 1; j <= 7; j++) {
        ModifyStyle(BP_CHECKBOX, 0, j);
        ModifyStyle(BP_RADIOBUTTON, 0, j);
    }
    for (j = 1; j <= 3; j++) {
        ModifyStyle(BP_GROUPBOX, 0, j);
    }

    SetCurrentTheme(VSCLASS_COMBOBOX);
    parts(CP_DROPDOWNBUTTON, CP_DROPDOWNBUTTONLEFT, 0, TMT_DIBDATA);

    SetCurrentTheme(VSCLASS_EDIT);
    parts(EP_EDITBORDER_NOSCROLL, EP_EDITBORDER_HVSCROLL, 0, TMT_DIBDATA);

    SetCurrentTheme(VSCLASS_TAB);
    parts(TABP_TABITEM, TABP_TOPTABITEMBOTHEDGE, 0, TMT_DIBDATA);

    SetCurrentTheme(VSCLASS_TRACKBAR);
    cube(TKP_THUMB, TKP_THUMBRIGHT, 0, 0, 1, 7);

    SetCurrentTheme(VSCLASS_LISTBOX);
    parts(LBCP_BORDER_HSCROLL, LBCP_ITEM, 0, TMT_DIBDATA);

    SetCurrentTheme(VSCLASS_SPIN);
    parts(SPNP_UP, SPNP_DOWNHORZ, 0, TMT_DIBDATA);

    SetCurrentTheme(VSCLASS_HEADERSTYLE);
    ModifyStyle(HP_HEADERITEM, 0, TMT_DIBDATA);

    for (LPCWSTR cls : {L"Toolbar", L"ExplorerMenu::Toolbar",
                        L"Alternate::Toolbar", L"Communications::Toolbar",
                        L"InfoPaneToolbar::Toolbar"}) {
        SetCurrentTheme(cls);
        parts(TP_BUTTON, TP_SPLITBUTTONDROPDOWN, 1, TMT_DIBDATA);
    }

    SetCurrentTheme(L"BreadcrumbBar");
    ModifyStyle(1, 0, TMT_DIBDATA);

    SetCurrentTheme(L"Explorer::TreeView");
    for (i = 1; i <= 6; i++) {
        for (j = 1; j <= 2; j++) {
            ModifyStyle(i, j, TMT_DIBDATA);
        }
    }

    SetCurrentTheme(L"Explorer::ListView");
    for (i = 1; i <= 10; i++) {
        for (j = 1; j <= 16; j++) {
            ModifyStyle(i, j, TMT_DIBDATA);
        }
    }

    SetCurrentTheme(L"PreviewPane");
    ModifyStyle(1, 1, TMT_DIBDATA);

    SetCurrentTheme(L"CommandModule");
    for (i = 1; i <= 11; i++) {
        if (i == 8) {
            continue;
        }
        ModifyStyle(i, 0, TMT_DIBDATA);
        ModifyStyle(i, 1, TMT_DIBDATA);
    }

    SetCurrentTheme(L"ItemsView");
    for (i = 1; i <= 7; i++) {
        ModifyStyle(3, i, TMT_DIBDATA);
    }

    SetCurrentTheme(L"ItemsView::Header");
    ModifyStyle(1, 0, TMT_DIBDATA);
    for (i = 1; i <= 16; i++) {
        for (j = 1; j <= 16; j++) {
            ModifyStyle(i, j, TMT_DIBDATA);
        }
    }

    SetCurrentTheme(L"ItemsView::ListView");
    for (i = 1; i <= 16; i++) {
        for (j = 1; j <= 16; j++) {
            ModifyStyle(i, j, TMT_DIBDATA);
        }
    }
    cube(8, 9, 1, 7, 1, 7);

    SetCurrentTheme(L"ListView");
    cube(8, 9, 1, 7, 1, 7);

    SetCurrentTheme(L"Explorer::ListView");
    cube(8, 9, 1, 7, 1, 7);

    SetCurrentTheme(L"Explorer::TreeView");
    cube(4, 4, 1, 7, 1, 7);

    SetCurrentTheme(L"BB::Toolbar");
    parts(1, 4, 0, TMT_DIBDATA);

    for (LPCWSTR cls :
         {L"Go::Toolbar", L"InactiveGo::Toolbar", L"MaxGo::Toolbar",
          L"LVPopup::Toolbar", L"LVPopupBottom::Toolbar"}) {
        SetCurrentTheme(cls);
        ModifyStyle(1, 1, TMT_DIBDATA);
    }

    SetCurrentTheme(L"InactiveBB::Toolbar");
    ModifyStyle(3, 1, TMT_DIBDATA);
    for (j = 1; j <= 6; j++) {
        ModifyStyle(4, j, j);
        ModifyStyle(4, j, TMT_DIBDATA);
    }

    SetCurrentTheme(L"InactiveBBComposited::Toolbar");
    for (j = 1; j <= 6; j++) {
        ModifyStyle(4, j, j);
        ModifyStyle(4, j, TMT_DIBDATA);
    }

    SetCurrentTheme(L"DragDrop");
    ModifyStyle(7, 0, TMT_DIBDATA);
    ModifyStyle(8, 0, TMT_DIBDATA);

    SetCurrentTheme(L"Header");
    ModifyStyle(1, 0, TMT_DIBDATA);

    SetCurrentTheme(L"PAUSE");
    for (j = 1; j <= 7; j++) {
        ModifyStyle(1, 0, j);
    }

    SetCurrentTheme(L"Tab");
    parts(1, 8, 1, TMT_DIBDATA);

    SetCurrentTheme(VSCLASS_MONTHCAL);
    for (i = 1; i <= 4; i++) {
        ModifyStyle(i, 0, TMT_DIBDATA);
        ModifyStyle(i, 1, TMT_DIBDATA);
    }
    for (j = 1; j <= 6; j++) {
        ModifyStyle(MC_GRIDCELLBACKGROUND, j, TMT_DIBDATA);
    }

    SetCurrentTheme(L"DatePicker");
    for (i = 1; i <= 2; i++) {
        for (j = 0; j <= 1; j++) {
            ModifyStyle(i, j, 1);
            ModifyStyle(i, j, TMT_DIBDATA);
        }
    }

    SetCurrentTheme(L"Rebar");
    ModifyStyle(6, 0, TMT_DIBDATA);
    parts(4, 6, 1, TMT_DIBDATA);

    for (LPCWSTR cls : {L"Navbar::Rebar", L"InactiveNavbar::Rebar"}) {
        SetCurrentTheme(cls);
        ModifyStyle(6, 0, TMT_DIBDATA);
        ModifyStyle(6, 1, TMT_DIBDATA);
    }

    SetCurrentTheme(L"Desktop::ListView");
    for (j = 0; j <= 9; j++) {
        ModifyStyle(1, j, TMT_DIBDATA);
    }

    SetCurrentTheme(L"TreeView");
    cube(0, 10, 0, 10, 0, 10);

    SetCurrentTheme(L"Navigation");
    cube(0, 10, 0, 10, 0, 10);

    SetCurrentTheme(L"CopyClose");
    cube(1, 1, 1, 7, 1, 7);

    SetCurrentTheme(L"SearchBox");
    cube(2, 2, 1, 7, 1, 7);

    SetCurrentTheme(L"SearchBoxComposited::SearchBox");
    cube(2, 2, 1, 7, 1, 7);

    SetCurrentTheme(L"SearchButton::Toolbar");
    cube(3, 4, 1, 7, 1, 7);

    SetCurrentTheme(L"TaskbandExtendedUI");  // Taskbar thumbnail media controls
    if (g_winver >= WIN_10) {
        cube(6, 9, 0, 1, TMT_DIBDATA, TMT_DIBDATA);
    } else {
        cube(8, 11, 0, 1, TMT_DIBDATA, TMT_DIBDATA);
    }

    if (g_settings.colorizeMenus) {
        SetCurrentTheme(L"Menu");
        for (int p : {14, 13, 12, 8, 7}) {
            ModifyStyle(p, 0, TMT_DIBDATA);
        }
        cube(11, 11, 0, 7, 0, 7);  // Menu checkbox
    }

    if (g_settings.colorizeProgressBar) {
        SetCurrentTheme(L"Progress");
        ModifyStyle(5, 4, TMT_DIBDATA);
        parts(3, 10, 1, TMT_DIBDATA);

        SetCurrentTheme(L"Indeterminate::Progress");
        parts(3, 10, 1, TMT_DIBDATA);

        SetCurrentTheme(L"AB::AddressBand");
        ModifyStyle(1, 1, TMT_DIBDATA);
    }

    // Legacy components.

    SetCurrentTheme(L"Communications::Rebar");
    ModifyStyle(6, 0, TMT_DIBDATA);

    SetCurrentTheme(L"StartPanel");
    ModifyStyle(1, 1, TMT_DIBDATA);

    SetCurrentTheme(L"StartMenu::Toolbar");
    ModifyStyle(10, 1, TMT_DIBDATA);
    ModifyStyle(12, 1, TMT_DIBDATA);

    SetCurrentTheme(L"StartPanelPriv");
    parts(1, 38, 0, TMT_DIBDATA);

    SetCurrentTheme(L"StartPanelComposited::StartPanelPriv");
    parts(1, 38, 0, TMT_DIBDATA);

    if (g_winver < WIN_8) {
        SetCurrentTheme(L"TaskDialog");
        for (i = 1; i <= 8; i++) {
            ModifyStyle(13, i, TMT_DIBDATA);
        }

        SetCurrentTheme(L"Header");
        cube(1, 7, 1, 12, 1, 7);

        SetCurrentTheme(L"ItemsView::Header");
        cube(1, 7, 1, 12, 1, 7);

        SetCurrentTheme(L"ScrollBar");
        cube(1, 10, 0, 0, 1, 4);

        // Aero Basic.
        SetCurrentTheme(L"TaskBar2::TaskBar");
        parts(1, 8, 0, 0);

        SetCurrentTheme(L"AltTab");
        parts(1, 11, 0, TMT_DIBDATA);

        SetCurrentTheme(L"BasicMenuMode::TaskbandExtendedUI");
        ModifyStyle(1, 0, 0);

        SetCurrentTheme(L"Window");
        parts(1, 13, 0, 0);
        for (int p : {15, 17, 18, 19, 21, 23}) {
            ModifyStyle(p, 4, 0);
        }
    }

    if (g_hTheme) {
        CloseThemeData(g_hTheme);
        g_hTheme = nullptr;
    }

    if (g_winver >= WIN_10) {
        ModifyDarkThemeStyles();
    }
}

////////////////////////////////////////////////////////////////////////////////
// Apply / restore

std::mutex g_mutex;
bool g_unloading = false;

bool IsHighContrast() {
    HIGHCONTRAST hc{};
    hc.cbSize = sizeof(hc);
    return SystemParametersInfo(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) &&
           (hc.dwFlags & HCF_HIGHCONTRASTON);
}

// Asks all windows to repaint with the new bitmaps. Without it, open windows
// show the new colors only when something else makes them repaint.
void RedrawAllWindows() {
    RedrawWindow(nullptr, nullptr, nullptr,
                 RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_ERASE);
}

// Returns whether anything was changed.
bool ApplyAccentColorizationLocked(bool force) {
    if (g_unloading) {
        return false;
    }

    // High contrast themes have their own colors, which shouldn't be tinted.
    // Switching to and from high contrast changes the theme, which resets the
    // bitmaps and system colors, and re-applies the colorization afterwards.
    if (IsHighContrast()) {
        Wh_Log(L"High contrast is on, not colorizing");
        g_accentValid = false;
        return false;
    }

    // Windows 10 1809+ sends WM_DWMCOLORIZATIONCOLORCHANGED several times per
    // change, so skip the work if the color is the same.
    if (!UpdateAccentColor() && !force) {
        return false;
    }

    ULONGLONG start = GetTickCount64();

    if (g_settings.colorizeSysColors) {
        ModifySysColors();
    }

    // A full scan is needed the first time and whenever the theme bitmaps may
    // have been reloaded (theme/DPI change, unlock). For an accent change
    // alone, the bitmaps found by the last scan are enough.
    bool fullScan = force || g_originalBitmaps.empty();
    if (fullScan) {
        ModifyStyles();
    } else {
        RecolorKnownBitmaps();
    }

    Wh_Log(L"%s: %zu bitmaps in %llu ms", fullScan ? L"Full scan" : L"Recolor",
           g_originalBitmaps.size(), GetTickCount64() - start);
    return true;
}

void ApplyAccentColorization(bool force) {
    bool changed;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        changed = ApplyAccentColorizationLocked(force);
    }
    if (changed) {
        RedrawAllWindows();
    }
}

// The theme was reloaded (theme change, high contrast on/off): its bitmaps
// are fresh, and the system colors come from the new theme.
void OnThemeReset() {
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_originalBitmaps.clear();
        g_originalSysColorsSaved = false;
        g_sysColorsModified = false;
    }
    ApplyAccentColorization(true);
}

void RestoreAll() {
    std::lock_guard<std::mutex> lock(g_mutex);
    // No more colorization from the message window after this point.
    g_unloading = true;
    RestoreBitmaps();
    RestoreSysColors();
    RedrawAllWindows();
}

////////////////////////////////////////////////////////////////////////////////
// Message window

constexpr WCHAR kWindowClass[] = L"WindhawkAccentColorizer";
HWND g_hWnd = nullptr;

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_DWMCOLORIZATIONCOLORCHANGED:
            ApplyAccentColorization(false);
            break;

        case WM_THEMECHANGED:
            OnThemeReset();
            break;

        case WM_SETTINGCHANGE:
            if (wParam == SPI_SETHIGHCONTRAST) {
                OnThemeReset();
            } else if (lParam &&
                       wcscmp((PCWSTR)lParam, L"ImmersiveColorSet") == 0) {
                // The accent color changed (also covered by
                // WM_DWMCOLORIZATIONCOLORCHANGED, but this one comes after
                // the registry is updated).
                ApplyAccentColorization(false);
            }
            break;

        case WM_DPICHANGED:
            ApplyAccentColorization(true);
            break;

        case WM_WTSSESSION_CHANGE:
            if (wParam == WTS_SESSION_UNLOCK) {
                ApplyAccentColorization(true);
            }
            break;

        case WM_DESTROY:
            WTSUnRegisterSessionNotification(hWnd);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

////////////////////////////////////////////////////////////////////////////////
// File redirection, runs in explorer.exe and in the Windhawk UI (VSCodium.exe)
//
// Some colors live in files instead of the visual style. Instead of rewriting
// those files (system files, or files under Program Files that updates
// replace), opening them for reading is redirected to a recolored copy in the
// mod's storage folder. The copy's folder name includes the colors, so a new
// accent color produces new copies.
//
// * explorer.exe: the Windows 11 File Explorer glyphs (AccentColorizer-E11),
//   SVG files under
//   %WINDIR%\SystemApps\<package>\FileExplorerExtensions\Assets\images\
//       contrast-standard\theme-{light,dark}\*.svg
// * Windhawk UI: the main script of its interface,
//   <Windhawk>\UI\resources\app\extensions\windhawk\webview\main.<hash>.js,
//   which uses the default Ant Design blue as its primary color.

namespace redirect {

enum class Target { kExplorer, kWindhawkUi };
Target g_target;

constexpr std::wstring_view kGlyphDirMarker =
    L"\\fileexplorerextensions\\assets\\images\\contrast-standard\\theme-";

constexpr std::wstring_view kWindhawkUiDir =
    L"\\extensions\\windhawk\\webview";

// Default colors of the glyphs.
constexpr char kDefaultLight[] = "#0078D4";
constexpr char kDefaultDark[] = "#4CC2FF";
constexpr char kDefaultSpotlight[] = "#0C59A4";

std::wstring g_cacheDir;
std::mutex g_mutex;
// Files that contain none of the replaced colors, so they aren't redirected.
std::unordered_set<std::wstring> g_unchangedFiles;

thread_local bool g_inHook = false;

std::string ToHex(DWORD rgb) {
    char buf[8];
    wsprintfA(buf, "#%02X%02X%02X", (rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF,
              rgb & 0xFF);
    return buf;
}

// Same blend as AccentColorizer-E11 uses for the Spotlight glyph.
DWORD BlendColors(DWORD color1, DWORD color2, int intensity) {
    auto channel = [&](int shift) {
        int c1 = (color1 >> shift) & 0xFF;
        int c2 = (color2 >> shift) & 0xFF;
        return (DWORD)lround((c1 * intensity + c2 * (255 - intensity)) / 255.0);
    };
    return (channel(16) << 16) | (channel(8) << 8) | channel(0);
}

// Case-insensitive replacement of a "#RRGGBB" color. Returns the number of
// replacements.
int ReplaceColor(std::string& text, const char* from, const std::string& to) {
    int count = 0;
    size_t len = strlen(from);
    for (size_t pos = 0; pos + len <= text.size();) {
        if (_strnicmp(text.data() + pos, from, len) == 0) {
            text.replace(pos, len, to);
            pos += to.size();
            count++;
        } else {
            pos++;
        }
    }
    return count;
}

// Exact replacement of every occurrence. Returns the number of replacements.
int ReplaceAll(std::string& text, std::string_view from, std::string_view to) {
    int count = 0;
    for (size_t pos = text.find(from); pos != std::string::npos;
         pos = text.find(from, pos + to.size())) {
        text.replace(pos, from.size(), to);
        count++;
    }
    return count;
}

bool ReadWholeFile(const std::wstring& path, std::string& out) {
    HANDLE h = CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                          OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        return false;
    }
    LARGE_INTEGER size;
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart < 64 * 1024 * 1024;
    if (ok) {
        out.resize((size_t)size.QuadPart);
        DWORD read = 0;
        ok = ReadFile(h, out.data(), (DWORD)out.size(), &read, nullptr) &&
             read == out.size();
    }
    CloseHandle(h);
    return ok;
}

bool WriteWholeFile(const std::wstring& path, const std::string& data) {
    // Write to a temporary file and move it into place, so that other threads
    // and processes never see a partially written file.
    std::wstring tmp = path + L"." + std::to_wstring(GetCurrentProcessId()) +
                       L"_" + std::to_wstring(GetCurrentThreadId()) + L".tmp";
    HANDLE h = CreateFile(tmp.c_str(), GENERIC_WRITE, 0, nullptr,
                          CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD written = 0;
    bool ok = WriteFile(h, data.data(), (DWORD)data.size(), &written,
                        nullptr) &&
              written == data.size();
    CloseHandle(h);
    if (!ok || !MoveFileEx(tmp.c_str(), path.c_str(),
                           MOVEFILE_REPLACE_EXISTING)) {
        DeleteFile(tmp.c_str());
        return ok && GetFileAttributes(path.c_str()) != INVALID_FILE_ATTRIBUTES;
    }
    return true;
}

// Suffix of the cache folder names for the given colors, e.g. "_776BAE_C6BBDD".
std::wstring ColorsSuffix(DWORD accent, DWORD accentLight2) {
    WCHAR suffix[32];
    wsprintf(suffix, L"_%06X_%06X", accent, accentLight2);
    return suffix;
}

// Deletes the cache folders for which `keep` returns false. Errors are
// ignored: a file still open by another process is deleted next time.
template <typename KeepFn>
void DeleteStaleCacheDirs(KeepFn&& keep) {
    WIN32_FIND_DATA fd;
    HANDLE find = FindFirstFile((g_cacheDir + L"\\*").c_str(), &fd);
    if (find == INVALID_HANDLE_VALUE) {
        return;
    }
    do {
        std::wstring_view name = fd.cFileName;
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || name == L"." ||
            name == L".." || keep(name)) {
            continue;
        }

        std::wstring dir = g_cacheDir + L"\\" + fd.cFileName;
        WIN32_FIND_DATA fileFd;
        HANDLE fileFind = FindFirstFile((dir + L"\\*").c_str(), &fileFd);
        if (fileFind != INVALID_HANDLE_VALUE) {
            do {
                if (!(fileFd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                    DeleteFile((dir + L"\\" + fileFd.cFileName).c_str());
                }
            } while (FindNextFile(fileFind, &fileFd));
            FindClose(fileFind);
        }
        if (RemoveDirectory(dir.c_str())) {
            Wh_Log(L"Deleted stale cache folder %s", fd.cFileName);
        }
    } while (FindNextFile(find, &fd));
    FindClose(find);
}

// Returns the NT path of the recolored copy of `originalPath`, creating it
// with `recolor` if needed, or an empty string if `recolor` changes nothing.
// `lowerPath` is the lowercase NT path, `subDir` the cache folder name, and
// `keep` tells which other cache folders to keep when a new one is created.
template <typename RecolorFn, typename KeepFn>
std::wstring GetRecoloredCopy(const std::wstring& lowerPath,
                              const std::wstring& originalPath,
                              const std::wstring& fileName,
                              const std::wstring& subDir,
                              RecolorFn&& recolor,
                              KeepFn&& keep) {
    std::wstring cacheDir = g_cacheDir + L"\\" + subDir;
    std::wstring cachePath = cacheDir + L"\\" + fileName;

    std::lock_guard<std::mutex> lock(g_mutex);

    std::wstring unchangedKey = lowerPath + L"|" + subDir;
    if (g_unchangedFiles.contains(unchangedKey)) {
        return {};
    }

    if (GetFileAttributes(cachePath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::string data;
        if (!ReadWholeFile(originalPath, data)) {
            return {};
        }

        if (recolor(data) == 0) {
            g_unchangedFiles.insert(unchangedKey);
            return {};
        }

        if (GetFileAttributes(cacheDir.c_str()) == INVALID_FILE_ATTRIBUTES) {
            // First file for these colors: the accent color changed.
            DeleteStaleCacheDirs(keep);
            g_unchangedFiles.clear();
            SHCreateDirectoryEx(nullptr, cacheDir.c_str(), nullptr);
        }
        if (!WriteWholeFile(cachePath, data)) {
            Wh_Log(L"Failed to write %s", cachePath.c_str());
            return {};
        }

        Wh_Log(L"Recolored %s", originalPath.c_str());
    }

    return L"\\??\\" + cachePath;
}

std::wstring GetGlyphRedirect(std::wstring_view ntPath) {
    // Fast checks first: this runs for every file explorer.exe opens.
    if (ntPath.size() < 4 + kGlyphDirMarker.size() ||
        _wcsnicmp(ntPath.data() + ntPath.size() - 4, L".svg", 4) != 0) {
        return {};
    }

    std::wstring lower(ntPath);
    std::transform(lower.begin(), lower.end(), lower.begin(), towlower);

    size_t markerPos = lower.find(kGlyphDirMarker);
    if (markerPos == std::wstring::npos) {
        return {};
    }

    std::wstring_view rest =
        std::wstring_view(lower).substr(markerPos + kGlyphDirMarker.size());
    bool light;
    if (rest.starts_with(L"light\\")) {
        light = true;
    } else if (rest.starts_with(L"dark\\")) {
        light = false;
    } else {
        return {};
    }

    size_t lastSlash = lower.rfind(L'\\');
    // Only files directly inside theme-light or theme-dark.
    if (lower.find(L'\\', markerPos + kGlyphDirMarker.size()) != lastSlash) {
        return {};
    }

    DWORD accent = GetImmersiveColor(L"ImmersiveSystemAccent");
    DWORD accentLight2 = GetImmersiveColor(L"ImmersiveSystemAccentLight2");
    DWORD spotlight = BlendColors(0x251840, accent, 82);

    // The source folder is part of the name, since several packages may
    // contain glyphs with the same names.
    size_t dirHash = std::hash<std::wstring_view>{}(
        std::wstring_view(lower).substr(0, lastSlash));
    std::wstring suffix = ColorsSuffix(accent, accentLight2);
    WCHAR subDir[64];
    wsprintf(subDir, L"%08X%s", (DWORD)dirHash, suffix.c_str());

    return GetRecoloredCopy(
        lower, std::wstring(ntPath.substr(4)),
        std::wstring(ntPath.substr(lastSlash + 1)), subDir,
        [&](std::string& svg) {
            int count = 0;
            if (light) {
                count += ReplaceColor(svg, kDefaultLight, ToHex(accent));
                // Windows Spotlight uses a different color.
                count += ReplaceColor(svg, kDefaultSpotlight, ToHex(spotlight));
            } else {
                count += ReplaceColor(svg, kDefaultDark, ToHex(accentLight2));
                count += ReplaceColor(svg, kDefaultLight, ToHex(accent));
            }
            return count;
        },
        // Keep the folders of the other packages for the same colors.
        [&](std::wstring_view name) { return name.ends_with(suffix); });
}

std::wstring GetWindhawkUiRedirect(std::wstring_view ntPath) {
    // Fast checks first: this runs for every file the UI opens.
    if (ntPath.size() < 4 + kWindhawkUiDir.size() ||
        _wcsnicmp(ntPath.data() + ntPath.size() - 3, L".js", 3) != 0) {
        return {};
    }

    std::wstring lower(ntPath);
    std::transform(lower.begin(), lower.end(), lower.begin(), towlower);

    // Only webview\main.<hash>.js.
    size_t lastSlash = lower.rfind(L'\\');
    if (lastSlash < kWindhawkUiDir.size() ||
        std::wstring_view(lower).substr(lastSlash - kWindhawkUiDir.size(),
                                        kWindhawkUiDir.size()) !=
            kWindhawkUiDir ||
        !std::wstring_view(lower).substr(lastSlash + 1).starts_with(L"main.")) {
        return {};
    }

    DWORD accent = GetImmersiveColor(L"ImmersiveSystemAccent");
    DWORD accentLight1 = GetImmersiveColor(L"ImmersiveSystemAccentLight1");
    DWORD accentLight2 = GetImmersiveColor(L"ImmersiveSystemAccentLight2");
    DWORD accentLight3 = GetImmersiveColor(L"ImmersiveSystemAccentLight3");

    // The file name changes with each Windhawk version, so it's part of the
    // folder name, and the folders of other versions are deleted.
    size_t pathHash = std::hash<std::wstring>{}(lower);
    std::wstring suffix = ColorsSuffix(accent, accentLight2);
    WCHAR subDir[64];
    wsprintf(subDir, L"%08X%s", (DWORD)pathHash, suffix.c_str());

    return GetRecoloredCopy(
        lower, std::wstring(ntPath.substr(4)),
        std::wstring(ntPath.substr(lastSlash + 1)), subDir,
        [&](std::string& js) {
            // All the replacements have the same length, so the file size
            // doesn't change.
            auto replace = [&](const char* key, const char* from, DWORD to) {
                std::string prefix = std::string(key) + "\"";
                return ReplaceAll(js, prefix + from + "\"",
                                  prefix + ToHex(to) + "\"");
            };
            int count = 0;
            // The Ant Design seed color, from which the primary color of
            // buttons, switches, sliders, selection, etc. is derived, in both
            // the light and the dark themes.
            count += replace("colorPrimary:", "#1677ff", accent);
            // Links, light theme.
            count += replace("\"--whui-link\":", "#1677ff", accent);
            count += replace("\"--whui-link-hover\":", "#4096ff", accentLight1);
            // Links, dark theme, with the lighter shades Windows uses in dark
            // mode.
            count += replace("\"--whui-link\":", "#388ed3", accentLight2);
            count += replace("\"--whui-link-hover\":", "#4daafc", accentLight3);
            return count;
        },
        [&](std::wstring_view name) { return name == subDir; });
}

// Given an NT path, returns the NT path of the recolored copy, or an empty
// string if the file needn't be redirected.
std::wstring GetRedirectedPath(std::wstring_view ntPath) {
    if (!ntPath.starts_with(L"\\??\\")) {
        return {};
    }
    switch (g_target) {
        case Target::kExplorer:
            return GetGlyphRedirect(ntPath);
        case Target::kWindhawkUi:
            return GetWindhawkUiRedirect(ntPath);
    }
    return {};
}

bool IsEnabled() {
    switch (g_target) {
        case Target::kExplorer:
            return g_settings.colorizeExplorerGlyphs;
        case Target::kWindhawkUi:
            return g_settings.colorizeWindhawkUi;
    }
    return false;
}

bool IsReadOnlyOpen(ACCESS_MASK access) {
    return (access & (GENERIC_WRITE | GENERIC_ALL | FILE_WRITE_DATA |
                      FILE_APPEND_DATA | FILE_WRITE_EA |
                      FILE_WRITE_ATTRIBUTES | DELETE | WRITE_DAC |
                      WRITE_OWNER)) == 0;
}

// Calls `open` with the object attributes redirected to the recolored copy if
// needed, falling back to the original path if that fails.
template <typename OpenFn>
NTSTATUS WithRedirect(POBJECT_ATTRIBUTES attrs, ACCESS_MASK access,
                      OpenFn&& open) {
    if (g_inHook || !IsEnabled() || !attrs || !attrs->ObjectName ||
        !attrs->ObjectName->Buffer || attrs->RootDirectory ||
        !IsReadOnlyOpen(access)) {
        return open(attrs);
    }

    g_inHook = true;
    std::wstring redirected = GetRedirectedPath(
        std::wstring_view(attrs->ObjectName->Buffer,
                          attrs->ObjectName->Length / sizeof(WCHAR)));
    g_inHook = false;

    if (redirected.empty()) {
        return open(attrs);
    }

    UNICODE_STRING name;
    name.Buffer = redirected.data();
    name.Length = (USHORT)(redirected.size() * sizeof(WCHAR));
    name.MaximumLength = name.Length;

    OBJECT_ATTRIBUTES newAttrs = *attrs;
    newAttrs.ObjectName = &name;

    NTSTATUS status = open(&newAttrs);
    if (!NT_SUCCESS(status)) {
        return open(attrs);
    }
    return status;
}

using NtCreateFile_t = NTSTATUS(NTAPI*)(PHANDLE, ACCESS_MASK,
                                        POBJECT_ATTRIBUTES, PIO_STATUS_BLOCK,
                                        PLARGE_INTEGER, ULONG, ULONG, ULONG,
                                        ULONG, PVOID, ULONG);
NtCreateFile_t NtCreateFile_Original;

NTSTATUS NTAPI NtCreateFile_Hook(PHANDLE FileHandle,
                                 ACCESS_MASK DesiredAccess,
                                 POBJECT_ATTRIBUTES ObjectAttributes,
                                 PIO_STATUS_BLOCK IoStatusBlock,
                                 PLARGE_INTEGER AllocationSize,
                                 ULONG FileAttributes,
                                 ULONG ShareAccess,
                                 ULONG CreateDisposition,
                                 ULONG CreateOptions,
                                 PVOID EaBuffer,
                                 ULONG EaLength) {
    auto open = [&](POBJECT_ATTRIBUTES attrs) {
        return NtCreateFile_Original(FileHandle, DesiredAccess, attrs,
                                     IoStatusBlock, AllocationSize,
                                     FileAttributes, ShareAccess,
                                     CreateDisposition, CreateOptions,
                                     EaBuffer, EaLength);
    };
    if (CreateDisposition != FILE_OPEN) {
        return open(ObjectAttributes);
    }
    return WithRedirect(ObjectAttributes, DesiredAccess, open);
}

using NtOpenFile_t = NTSTATUS(NTAPI*)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES,
                                      PIO_STATUS_BLOCK, ULONG, ULONG);
NtOpenFile_t NtOpenFile_Original;

NTSTATUS NTAPI NtOpenFile_Hook(PHANDLE FileHandle,
                               ACCESS_MASK DesiredAccess,
                               POBJECT_ATTRIBUTES ObjectAttributes,
                               PIO_STATUS_BLOCK IoStatusBlock,
                               ULONG ShareAccess,
                               ULONG OpenOptions) {
    auto open = [&](POBJECT_ATTRIBUTES attrs) {
        return NtOpenFile_Original(FileHandle, DesiredAccess, attrs,
                                   IoStatusBlock, ShareAccess, OpenOptions);
    };
    return WithRedirect(ObjectAttributes, DesiredAccess, open);
}

// Returns whether the current process is the Windhawk UI: a VSCodium.exe
// next to Windhawk's VS Code extension.
bool IsWindhawkUiProcess(const std::wstring& exePath) {
    size_t lastSlash = exePath.rfind(L'\\');
    if (lastSlash == std::wstring::npos ||
        _wcsicmp(exePath.c_str() + lastSlash + 1, L"VSCodium.exe") != 0) {
        return false;
    }
    std::wstring manifest = exePath.substr(0, lastSlash) +
                            L"\\resources\\app\\extensions\\windhawk\\"
                            L"package.json";
    return GetFileAttributes(manifest.c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool Init() {
    WCHAR exePath[MAX_PATH];
    DWORD len = GetModuleFileName(nullptr, exePath, ARRAYSIZE(exePath));
    if (!len || len == ARRAYSIZE(exePath)) {
        return false;
    }

    PCWSTR exeName = wcsrchr(exePath, L'\\');
    exeName = exeName ? exeName + 1 : exePath;

    PCWSTR cacheSubDir;
    if (_wcsicmp(exeName, L"explorer.exe") == 0) {
        g_target = Target::kExplorer;
        cacheSubDir = L"\\explorer-glyphs";
    } else if (IsWindhawkUiProcess(exePath)) {
        g_target = Target::kWindhawkUi;
        cacheSubDir = L"\\windhawk-ui";
    } else {
        // Another VSCodium installation.
        return false;
    }

    if (!LoadImmersiveColorFunctions()) {
        Wh_Log(L"Immersive color functions not available");
        return false;
    }

    WCHAR storage[MAX_PATH];
    if (Wh_GetModStoragePath(storage, ARRAYSIZE(storage))) {
        g_cacheDir = storage;
    } else {
        GetTempPath(ARRAYSIZE(storage), storage);
        g_cacheDir = std::wstring(storage) + L"WindhawkAccentColorizer";
    }
    g_cacheDir += cacheSubDir;

    HMODULE ntdll = GetModuleHandle(L"ntdll.dll");
    auto pNtCreateFile = GetProcAddress(ntdll, "NtCreateFile");
    auto pNtOpenFile = GetProcAddress(ntdll, "NtOpenFile");
    if (!pNtCreateFile || !pNtOpenFile) {
        return false;
    }

    Wh_SetFunctionHook((void*)pNtCreateFile, (void*)NtCreateFile_Hook,
                       (void**)&NtCreateFile_Original);
    Wh_SetFunctionHook((void*)pNtOpenFile, (void*)NtOpenFile_Hook,
                       (void**)&NtOpenFile_Original);
    return true;
}

}  // namespace redirect

////////////////////////////////////////////////////////////////////////////////
// Windhawk UI (windhawk-ui.exe)
//
// The Windhawk window is a Tauri app: its interface is embedded, compressed,
// in the executable and shown with WebView2, so there's no file to redirect.
// Instead, a script that recolors the default Ant Design blue is added to its
// WebView2 before the page loads:
//
// 1. When EmbeddedBrowserWebView.dll (the WebView2 runtime client) is loaded,
//    its CreateWebViewEnvironmentWithOptionsInternal export is hooked, and the
//    environment-created handler is wrapped.
// 2. When the environment is created, its CreateCoreWebView2Controller method
//    is hooked, and the controller-created handler is wrapped.
// 3. When the controller is created, the script is added with
//    AddScriptToExecuteOnDocumentCreated, before the app's own handler runs
//    and navigates.
//
// COM vtable slots, from the WebView2 SDK header (published COM interfaces
// don't change):
//   ICoreWebView2Environment::CreateCoreWebView2Controller  3
//   ICoreWebView2Controller::get_CoreWebView2               25
//   ICoreWebView2::AddScriptToExecuteOnDocumentCreated      27
//   Completed handlers' Invoke                              3

namespace webview {

// {4e8a3389-c9d8-4bd2-b6b5-124fee6cc14d}
constexpr GUID IID_EnvironmentCompletedHandler = {
    0x4e8a3389, 0xc9d8, 0x4bd2, {0xb6, 0xb5, 0x12, 0x4f, 0xee, 0x6c, 0xc1, 0x4d}};
// {6c4819f3-c9b7-4260-8127-c9f5bde7f68c}
constexpr GUID IID_ControllerCompletedHandler = {
    0x6c4819f3, 0xc9b7, 0x4260, {0x81, 0x27, 0xc9, 0xf5, 0xbd, 0xe7, 0xf6, 0x8c}};
// {b99369f3-9b11-47b5-bc6f-8e7895fcea17}
constexpr GUID IID_AddScriptCompletedHandler = {
    0xb99369f3, 0x9b11, 0x47b5, {0xbc, 0x6f, 0x8e, 0x78, 0x95, 0xfc, 0xea, 0x17}};

// {ee0eb9df-6f12-46ce-b53f-3f47b9c928e0}
constexpr GUID IID_Environment10 = {
    0xee0eb9df, 0x6f12, 0x46ce, {0xb5, 0x3f, 0x3f, 0x47, 0xb9, 0xc9, 0x28, 0xe0}};

constexpr int kSlotCreateController = 3;
// ICoreWebView2Environment10::CreateCoreWebView2ControllerWithOptions, used
// by recent versions of Tauri.
constexpr int kSlotCreateControllerWithOptions = 21;
constexpr int kSlotGetCoreWebView2 = 25;
constexpr int kSlotAddScriptOnDocumentCreated = 27;

void* GetVtableEntry(IUnknown* object, int slot) {
    return (*reinterpret_cast<void***>(object))[slot];
}

// The recoloring script. %R%, %G% and %B% are replaced with the accent color.
// Colors whose hue is in the range of the Ant Design blue palette are mapped,
// in HSL, to the accent color: they get its hue, their saturation is scaled,
// and their lightness is scaled piecewise, so that the primary color (#1677ff
// in the light theme, #1668dc in the dark one) becomes exactly the accent
// color while white stays white and black stays black (light tints stay
// light). The DOM and CSSOM entry points (style element contents,
// insertRule, setAttribute, element.style) are wrapped, so that colors are
// fixed before they reach the page and the original blue is never painted;
// a MutationObserver catches anything else.
constexpr WCHAR kScriptTemplate[] = LR"JS((() => {
  if (window.__accentColorizer) return;
  window.__accentColorizer = true;
  const toHsl = (r, g, b) => {
    r /= 255; g /= 255; b /= 255;
    const mx = Math.max(r, g, b), mn = Math.min(r, g, b), d = mx - mn;
    const l = (mx + mn) / 2;
    let h = 0;
    if (d) {
      if (mx === r) h = ((g - b) / d) % 6;
      else if (mx === g) h = (b - r) / d + 2;
      else h = (r - g) / d + 4;
      h *= 60;
      if (h < 0) h += 360;
    }
    return {h, s: d ? d / (1 - Math.abs(2 * l - 1)) : 0, l};
  };
  const fromHsl = (h, s, l) => {
    const a = s * Math.min(l, 1 - l);
    const f = n => {
      const k = (n + h / 30) % 12;
      return Math.round((l - a * Math.max(-1, Math.min(k - 3, 9 - k, 1))) * 255);
    };
    return [f(0), f(8), f(4)];
  };
  const A = toHsl(%R%, %G%, %B%);
  // The primary colors the accent color replaces: #1677ff in the light theme,
  // #1668dc in the dark one. The dark theme is detected from the system
  // setting, or from dark theme colors seen in the page.
  const P_LIGHT = toHsl(0x16, 0x77, 0xff);
  const P_DARK = toHsl(0x16, 0x68, 0xdc);
  const darkMedia = window.matchMedia('(prefers-color-scheme: dark)');
  let darkSeen = false;
  const reference = () => (darkSeen || darkMedia.matches) ? P_DARK : P_LIGHT;
  const map = (r, g, b) => {
    const c = toHsl(r, g, b);
    if (c.h < 195 || c.h > 232 || c.s < 0.05 || c.l < 0.06 || c.l > 0.985) {
      return null;
    }
    const P = reference();
    const s = Math.min(1, c.s * A.s / P.s);
    const l = c.l <= P.l ? c.l * A.l / P.l
                         : 1 - (1 - c.l) * (1 - A.l) / (1 - P.l);
    return fromHsl(A.h, s, l);
  };

  // Colors this script produced. They're left alone, so that fixing a text
  // twice changes nothing, even if the accent color is itself a blue.
  const produced = new Set();
  const hex = n => n.toString(16).padStart(2, '0');
  const quick = /#|rgb/i;
  const re = /#([0-9a-f]{8}|[0-9a-f]{6}|[0-9a-f]{3})\b|rgba?\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*(,\s*[\d.]+%?\s*)?\)/gi;
  const fix = t => {
    if (typeof t !== 'string' || !quick.test(t)) return t;
    if (!darkSeen && /#1668dc|#388ed3/i.test(t)) darkSeen = true;
    return t.replace(re, (m, hx, r, g, b, a) => {
      let rgb;
      if (hx) {
        if (hx.length === 3) hx = hx.replace(/./g, '$&$&');
        rgb = [0, 2, 4].map(i => parseInt(hx.substr(i, 2), 16));
      } else {
        rgb = [+r, +g, +b];
      }
      if (produced.has(rgb.join())) return m;
      const n = map(...rgb);
      if (!n) return m;
      produced.add(n.join());
      if (hx) return '#' + n.map(hex).join('') + hx.substr(6);
      return a ? 'rgba(' + n.join(', ') + a + ')' : 'rgb(' + n.join(', ') + ')';
    });
  };
  const fixAny = v => typeof v === 'string' ? fix(v) : v;

  // The colors are fixed before they reach the page, so that the original
  // blue is never painted (no flicker, and no transitions from blue).
  const tryPatch = f => { try { f(); } catch (e) {} };

  // Style element contents (Ant Design injects its CSS this way).
  for (const [proto, prop] of [[Node.prototype, 'textContent'],
                               [Element.prototype, 'innerHTML'],
                               [HTMLElement.prototype, 'innerText']]) {
    tryPatch(() => {
      const d = Object.getOwnPropertyDescriptor(proto, prop);
      if (!d || !d.set) return;
      Object.defineProperty(HTMLStyleElement.prototype, prop, {
        configurable: true, enumerable: d.enumerable,
        get() { return d.get.call(this); },
        set(v) { d.set.call(this, v == null ? v : fix(String(v))); },
      });
    });
  }
  for (const name of ['appendChild', 'insertBefore', 'replaceChild']) {
    tryPatch(() => {
      const orig = Node.prototype[name];
      Node.prototype[name] = function (child, ...rest) {
        if (child && child.nodeType === 3 && this instanceof HTMLStyleElement) {
          child.data = fix(child.data);
        }
        return orig.call(this, child, ...rest);
      };
    });
  }

  // CSSOM.
  for (const proto of [CSSStyleSheet.prototype, window.CSSGroupingRule && CSSGroupingRule.prototype]) {
    if (!proto || !proto.insertRule) continue;
    tryPatch(() => {
      const orig = proto.insertRule;
      proto.insertRule = function (rule, ...rest) { return orig.call(this, fixAny(rule), ...rest); };
    });
  }
  for (const name of ['replace', 'replaceSync']) {
    tryPatch(() => {
      const orig = CSSStyleSheet.prototype[name];
      if (!orig) return;
      CSSStyleSheet.prototype[name] = function (text) { return orig.call(this, fixAny(text)); };
    });
  }

  // Attributes.
  const ATTRS = ['style', 'fill', 'stroke', 'stop-color', 'color'];
  const ATTR_SET = new Set(ATTRS);
  const setAttribute = Element.prototype.setAttribute;
  tryPatch(() => {
    Element.prototype.setAttribute = function (name, value) {
      return setAttribute.call(this, name,
          ATTR_SET.has(String(name).toLowerCase()) ? fix(String(value)) : value);
    };
    const setAttributeNS = Element.prototype.setAttributeNS;
    Element.prototype.setAttributeNS = function (ns, name, value) {
      return setAttributeNS.call(this, ns, name,
          ATTR_SET.has(String(name).toLowerCase()) ? fix(String(value)) : value);
    };
  });

  // Inline styles: element.style.color = ..., setProperty, cssText.
  const CSD = CSSStyleDeclaration.prototype;
  tryPatch(() => {
    const orig = CSD.setProperty;
    CSD.setProperty = function (p, v, ...rest) { return orig.call(this, p, fixAny(v), ...rest); };
  });
  tryPatch(() => {
    const d = Object.getOwnPropertyDescriptor(CSD, 'cssText');
    Object.defineProperty(CSD, 'cssText', {
      ...d, set(v) { d.set.call(this, fixAny(v)); },
    });
  });
  const proxies = new WeakMap();
  const styleProxy = decl => {
    let p = proxies.get(decl);
    if (!p) {
      p = new Proxy(decl, {
        get(target, prop) {
          const v = Reflect.get(target, prop, target);
          return typeof v === 'function' ? v.bind(target) : v;
        },
        set(target, prop, value) {
          return Reflect.set(target, prop, fixAny(value), target);
        },
      });
      proxies.set(decl, p);
    }
    return p;
  };
  for (const proto of [HTMLElement.prototype, SVGElement.prototype]) {
    tryPatch(() => {
      const d = Object.getOwnPropertyDescriptor(proto, 'style');
      if (!d || !d.get) return;
      Object.defineProperty(proto, 'style', {
        ...d,
        get() { return styleProxy(d.get.call(this)); },
        set(v) { d.set.call(this, fixAny(v)); },
      });
    });
  }

  // A fallback for anything that got past the above (the parsed HTML, text
  // nodes edited directly, etc.). Since fixing is idempotent, the changes made
  // here don't cause loops.
  const doStyle = el => {
    const t = el.textContent;
    const n = fix(t);
    if (n !== t) el.textContent = n;
  };
  const doAttr = (el, name) => {
    const v = el.getAttribute(name);
    if (!v) return;
    const n = fix(v);
    if (n !== v) setAttribute.call(el, name, n);
  };
  const doElement = el => {
    if (el.tagName === 'STYLE') doStyle(el);
    else for (const name of ATTRS) doAttr(el, name);
  };
  const walk = node => {
    if (node.nodeType !== 1) return;
    doElement(node);
    node.querySelectorAll('style,[style],[fill],[stroke],[stop-color],[color]').forEach(doElement);
  };
  new MutationObserver(records => {
    for (const r of records) {
      if (r.type === 'childList') {
        r.addedNodes.forEach(walk);
        if (r.target.tagName === 'STYLE') doStyle(r.target);
      } else if (r.type === 'characterData') {
        const p = r.target.parentNode;
        if (p && p.tagName === 'STYLE') doStyle(p);
      } else if (r.target.tagName !== 'STYLE') {
        doAttr(r.target, r.attributeName);
      }
    }
  }).observe(document, {childList: true, subtree: true, characterData: true,
                        attributes: true, attributeFilter: ATTRS});
  if (document.documentElement) walk(document.documentElement);
  document.addEventListener('DOMContentLoaded', () => walk(document.documentElement));
})();)JS";

std::wstring BuildScript() {
    COLORREF accent;
    if (!ReadAccentColor(&accent)) {
        return {};
    }
    std::wstring script = kScriptTemplate;
    auto replace = [&](std::wstring_view key, int value) {
        size_t pos = script.find(key);
        if (pos != std::wstring::npos) {
            script.replace(pos, key.size(), std::to_wstring(value));
        }
    };
    replace(L"%R%", GetRValue(accent));
    replace(L"%G%", GetGValue(accent));
    replace(L"%B%", GetBValue(accent));

    Wh_Log(L"Windhawk UI accent: #%02X%02X%02X", GetRValue(accent),
           GetGValue(accent), GetBValue(accent));
    return script;
}

// A minimal COM object for a completed handler: IUnknown plus Invoke at
// slot 3, which calls `onInvoke`.
template <typename Arg>
class Handler final : public IUnknown {
   public:
    using Callback = HRESULT (*)(Handler* self, HRESULT result, Arg arg);

    Handler(const GUID& iid, Callback onInvoke, IUnknown* inner)
        : m_iid(iid), m_onInvoke(onInvoke), m_inner(inner) {
        if (m_inner) {
            m_inner->AddRef();
        }
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid,
                                             void** ppv) override {
        if (!ppv) {
            return E_POINTER;
        }
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, m_iid)) {
            *ppv = static_cast<IUnknown*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return ++m_refs; }

    ULONG STDMETHODCALLTYPE Release() override {
        ULONG refs = --m_refs;
        if (refs == 0) {
            delete this;
        }
        return refs;
    }

    // Slot 3.
    virtual HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, Arg arg) {
        return m_onInvoke(this, result, arg);
    }

    // The handler this one wraps, if any.
    IUnknown* Inner() { return m_inner; }

   private:
    // Not virtual, so that Invoke stays at slot 3.
    ~Handler() {
        if (m_inner) {
            m_inner->Release();
        }
    }

    GUID m_iid;
    Callback m_onInvoke;
    IUnknown* m_inner;
    std::atomic<ULONG> m_refs{1};
};

// Calls Invoke (slot 3) of a completed handler.
template <typename Arg>
HRESULT InvokeHandler(IUnknown* handler, HRESULT result, Arg arg) {
    using Invoke_t = HRESULT(STDMETHODCALLTYPE*)(IUnknown*, HRESULT, Arg);
    return reinterpret_cast<Invoke_t>(GetVtableEntry(handler, 3))(handler,
                                                                   result, arg);
}

// Whether `p` looks like a COM object: readable, with a vtable whose first
// entry points to executable code. Used before calling methods on an argument
// of an undocumented function.
bool LooksLikeComObject(void* p) {
    auto isMapped = [](const void* address, DWORD protectMask) {
        MEMORY_BASIC_INFORMATION mbi;
        return address &&
               VirtualQuery(address, &mbi, sizeof(mbi)) == sizeof(mbi) &&
               mbi.State == MEM_COMMIT && (mbi.Protect & protectMask) &&
               !(mbi.Protect & PAGE_GUARD);
    };
    constexpr DWORD kReadable = PAGE_READONLY | PAGE_READWRITE |
                                PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                                PAGE_EXECUTE_READWRITE;
    constexpr DWORD kExecutable = PAGE_EXECUTE | PAGE_EXECUTE_READ |
                                  PAGE_EXECUTE_READWRITE |
                                  PAGE_EXECUTE_WRITECOPY;
    if (!isMapped(p, kReadable)) {
        return false;
    }
    void** vtable = *reinterpret_cast<void***>(p);
    if (!isMapped(vtable, kReadable)) {
        return false;
    }
    return isMapped(vtable[0], kExecutable);
}

HRESULT AddScriptCompleted(Handler<PCWSTR>*, HRESULT result, PCWSTR) {
    if (FAILED(result)) {
        Wh_Log(L"AddScriptToExecuteOnDocumentCreated failed: 0x%08X",
               (DWORD)result);
    }
    return S_OK;
}

void AddScript(IUnknown* controller) {
    using GetCoreWebView2_t =
        HRESULT(STDMETHODCALLTYPE*)(IUnknown*, IUnknown**);
    IUnknown* coreWebView2 = nullptr;
    HRESULT hr = reinterpret_cast<GetCoreWebView2_t>(
        GetVtableEntry(controller, kSlotGetCoreWebView2))(controller,
                                                          &coreWebView2);
    if (FAILED(hr) || !coreWebView2) {
        Wh_Log(L"get_CoreWebView2 failed: 0x%08X", (DWORD)hr);
        return;
    }

    std::wstring script = BuildScript();
    if (!script.empty()) {
        using AddScript_t =
            HRESULT(STDMETHODCALLTYPE*)(IUnknown*, PCWSTR, IUnknown*);
        auto* completed = new Handler<PCWSTR>(IID_AddScriptCompletedHandler,
                                              AddScriptCompleted, nullptr);
        hr = reinterpret_cast<AddScript_t>(GetVtableEntry(
            coreWebView2, kSlotAddScriptOnDocumentCreated))(
            coreWebView2, script.c_str(), completed);
        completed->Release();
        Wh_Log(L"Added the recoloring script: 0x%08X", (DWORD)hr);
    }

    coreWebView2->Release();
}

HRESULT ControllerCompleted(Handler<IUnknown*>* self,
                            HRESULT result,
                            IUnknown* controller) {
    if (SUCCEEDED(result) && controller && g_settings.colorizeWindhawkUi) {
        AddScript(controller);
    }
    return InvokeHandler(self->Inner(), result, controller);
}

using CreateController_t = HRESULT(STDMETHODCALLTYPE*)(IUnknown* environment,
                                                       HWND parentWindow,
                                                       IUnknown* handler);
CreateController_t CreateController_Original;

HRESULT STDMETHODCALLTYPE CreateController_Hook(IUnknown* environment,
                                                HWND parentWindow,
                                                IUnknown* handler) {
    if (!handler) {
        return CreateController_Original(environment, parentWindow, handler);
    }
    auto* wrapper = new Handler<IUnknown*>(IID_ControllerCompletedHandler,
                                           ControllerCompleted, handler);
    HRESULT hr = CreateController_Original(environment, parentWindow, wrapper);
    wrapper->Release();
    return hr;
}

using CreateControllerWithOptions_t =
    HRESULT(STDMETHODCALLTYPE*)(IUnknown* environment10,
                                HWND parentWindow,
                                IUnknown* options,
                                IUnknown* handler);
CreateControllerWithOptions_t CreateControllerWithOptions_Original;

HRESULT STDMETHODCALLTYPE CreateControllerWithOptions_Hook(IUnknown* environment10,
                                                           HWND parentWindow,
                                                           IUnknown* options,
                                                           IUnknown* handler) {
    if (!handler) {
        return CreateControllerWithOptions_Original(environment10, parentWindow,
                                                    options, handler);
    }
    auto* wrapper = new Handler<IUnknown*>(IID_ControllerCompletedHandler,
                                           ControllerCompleted, handler);
    HRESULT hr = CreateControllerWithOptions_Original(environment10,
                                                      parentWindow, options,
                                                      wrapper);
    wrapper->Release();
    return hr;
}

std::atomic<bool> g_createControllerHooked = false;

HRESULT EnvironmentCompleted(Handler<IUnknown*>* self,
                             HRESULT result,
                             IUnknown* environment) {
    if (SUCCEEDED(result) && environment && !g_createControllerHooked.exchange(true)) {
        void* createController =
            GetVtableEntry(environment, kSlotCreateController);
        bool ok = Wh_SetFunctionHook(createController,
                                     (void*)CreateController_Hook,
                                     (void**)&CreateController_Original);

        // The WithOptions variant, if the runtime has it.
        IUnknown* environment10 = nullptr;
        if (SUCCEEDED(environment->QueryInterface(IID_Environment10,
                                                  (void**)&environment10)) &&
            environment10) {
            void* createWithOptions = GetVtableEntry(
                environment10, kSlotCreateControllerWithOptions);
            ok = Wh_SetFunctionHook(createWithOptions,
                                    (void*)CreateControllerWithOptions_Hook,
                                    (void**)&CreateControllerWithOptions_Original) &&
                 ok;
            environment10->Release();
        }

        ok = Wh_ApplyHookOperations() && ok;
        Wh_Log(L"Hooked the controller creation methods: %d", ok);
    }
    return InvokeHandler(self->Inner(), result, environment);
}

// Undocumented export of EmbeddedBrowserWebView.dll, called by the WebView2
// loader. The completed handler is the fifth argument; it's validated before
// being wrapped, and the extra arguments are forwarded unchanged in case the
// function takes more.
using CreateEnvironmentInternal_t = HRESULT(WINAPI*)(void*, void*, void*,
                                                     void*, void*, void*,
                                                     void*, void*);
CreateEnvironmentInternal_t CreateEnvironmentInternal_Original;

HRESULT WINAPI CreateEnvironmentInternal_Hook(void* a1, void* a2, void* a3,
                                              void* a4, void* handlerArg,
                                              void* a6, void* a7, void* a8) {
    IUnknown* handler = static_cast<IUnknown*>(handlerArg);
    IUnknown* checked = nullptr;
    if (LooksLikeComObject(handler) &&
        SUCCEEDED(handler->QueryInterface(IID_EnvironmentCompletedHandler,
                                          (void**)&checked)) &&
        checked) {
        checked->Release();
        Wh_Log(L"Wrapping the WebView2 environment handler");
        auto* wrapper = new Handler<IUnknown*>(IID_EnvironmentCompletedHandler,
                                               EnvironmentCompleted, handler);
        HRESULT hr = CreateEnvironmentInternal_Original(a1, a2, a3, a4, wrapper,
                                                        a6, a7, a8);
        wrapper->Release();
        return hr;
    }

    Wh_Log(L"Unexpected CreateWebViewEnvironmentWithOptionsInternal arguments");
    return CreateEnvironmentInternal_Original(a1, a2, a3, a4, handlerArg, a6,
                                              a7, a8);
}

std::atomic<bool> g_webViewDllHooked = false;

// Returns whether the hook was set. `apply` is false during Wh_ModInit, where
// Windhawk applies the hooks itself.
bool HookWebViewDll(HMODULE module, bool apply) {
    if (g_webViewDllHooked.exchange(true)) {
        return true;
    }
    void* createEnvironment =
        (void*)GetProcAddress(module, "CreateWebViewEnvironmentWithOptionsInternal");
    if (!createEnvironment) {
        Wh_Log(L"CreateWebViewEnvironmentWithOptionsInternal not found");
        return false;
    }
    bool ok = Wh_SetFunctionHook(createEnvironment,
                                 (void*)CreateEnvironmentInternal_Hook,
                                 (void**)&CreateEnvironmentInternal_Original);
    if (ok && apply) {
        ok = Wh_ApplyHookOperations();
    }
    Wh_Log(L"Hooked EmbeddedBrowserWebView.dll: %d", ok);
    return ok;
}

using LoadLibraryExW_t = HMODULE(WINAPI*)(LPCWSTR, HANDLE, DWORD);
LoadLibraryExW_t LoadLibraryExW_Original;

HMODULE WINAPI LoadLibraryExW_Hook(LPCWSTR lpLibFileName,
                                   HANDLE hFile,
                                   DWORD dwFlags) {
    HMODULE module = LoadLibraryExW_Original(lpLibFileName, hFile, dwFlags);
    if (module && !g_webViewDllHooked && lpLibFileName &&
        !(dwFlags & (LOAD_LIBRARY_AS_DATAFILE |
                     LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE |
                     LOAD_LIBRARY_AS_IMAGE_RESOURCE))) {
        PCWSTR name = wcsrchr(lpLibFileName, L'\\');
        name = name ? name + 1 : lpLibFileName;
        if (_wcsicmp(name, L"EmbeddedBrowserWebView.dll") == 0) {
            HookWebViewDll(module, true);
        }
    }
    return module;
}

bool Init() {
    if (HMODULE module = GetModuleHandle(L"EmbeddedBrowserWebView.dll")) {
        // Already loaded: the window exists, and the script applies the next
        // time the Windhawk UI is opened.
        return HookWebViewDll(module, false);
    }

    HMODULE kernelBase = GetModuleHandle(L"kernelbase.dll");
    void* loadLibraryExW =
        kernelBase ? (void*)GetProcAddress(kernelBase, "LoadLibraryExW")
                   : nullptr;
    if (!loadLibraryExW) {
        return false;
    }
    return Wh_SetFunctionHook(loadLibraryExW, (void*)LoadLibraryExW_Hook,
                              (void**)&LoadLibraryExW_Original);
}

}  // namespace webview

////////////////////////////////////////////////////////////////////////////////
// Ableton Live: its theme's accent color
//
// When Live opens a theme file (*.ask), the theme's ChosenDefault value (its
// yellow/orange accent) is replaced, wherever that exact value appears, with
// a shade of the Windows accent palette, and Live gets a copy of the theme.
// The original files are never modified.

namespace ableton {

struct Rgb {
    BYTE r, g, b;
};

bool IsHex(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
           (c >= 'A' && c <= 'F');
}

char Lower(char c) {
    return (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c;
}

int HexVal(char c) {
    c = Lower(c);
    return c <= '9' ? c - '0' : c - 'a' + 10;
}

bool ParseHex6(const char* p, Rgb& out) {
    for (int i = 0; i < 6; i++) {
        if (!IsHex(p[i])) {
            return false;
        }
    }
    out.r = BYTE(HexVal(p[0]) * 16 + HexVal(p[1]));
    out.g = BYTE(HexVal(p[2]) * 16 + HexVal(p[3]));
    out.b = BYTE(HexVal(p[4]) * 16 + HexVal(p[5]));
    return true;
}

// WCAG relative luminance.
double Luminance(Rgb c) {
    auto ch = [](BYTE v) {
        double s = v / 255.0;
        return s <= 0.03928 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * ch(c.r) + 0.7152 * ch(c.g) + 0.0722 * ch(c.b);
}

double Contrast(Rgb a, Rgb b) {
    double la = Luminance(a), lb = Luminance(b);
    if (la < lb) {
        std::swap(la, lb);
    }
    return (la + 0.05) / (lb + 0.05);
}

// AccentPalette order: Light3, Light2, Light1, Base, Dark1, Dark2, Dark3.
constexpr int kBase = 3;

// Returns the palette index for the setting, or -1 for "auto".
int ShadeSetting() {
    PCWSTR s = Wh_GetStringSetting(L"abletonShade");
    int idx = -1;
    static const PCWSTR kShades[] = {L"light3", L"light2", L"light1", L"base",
                                     L"dark1",  L"dark2",  L"dark3"};
    for (int i = 0; i < 7; i++) {
        if (wcscmp(s, kShades[i]) == 0) {
            idx = i;
        }
    }
    Wh_FreeStringSetting(s);
    return idx;
}

bool ReadPalette(Rgb pal[7]) {
    BYTE data[32];
    DWORD size = sizeof(data);
    if (RegGetValue(
            HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent",
            L"AccentPalette", RRF_RT_REG_BINARY, nullptr, data,
            &size) != ERROR_SUCCESS ||
        size < 28) {
        return false;
    }
    for (int i = 0; i < 7; i++) {
        pal[i] = {data[i * 4], data[i * 4 + 1], data[i * 4 + 2]};
    }
    return true;
}

// Picks the shade closest to the base that reaches a contrast of 4.5:1 with
// `text`. Ties go toward the side that moves away from the text color. If no
// shade is readable enough, returns the one with the best contrast.
int PickReadableShade(const Rgb pal[7], Rgb text) {
    constexpr double kMinContrast = 4.5;
    bool darkText = Luminance(text) < 0.18;

    int best = kBase;
    double bestContrast = 0;
    for (int dist = 0; dist <= 3; dist++) {
        int candidates[2];
        int n = 0;
        if (dist == 0) {
            candidates[n++] = kBase;
        } else {
            int lighter = kBase - dist, darker = kBase + dist;
            candidates[n++] = darkText ? lighter : darker;
            candidates[n++] = darkText ? darker : lighter;
        }
        for (int k = 0; k < n; k++) {
            double c = Contrast(pal[candidates[k]], text);
            if (c >= kMinContrast) {
                return candidates[k];
            }
            if (c > bestContrast) {
                bestContrast = c;
                best = candidates[k];
            }
        }
    }
    return best;
}

// Returns the accent color to use for this theme as "rrggbb".
bool GetAccentHex(const std::string& xml, char out[7]) {
    Rgb color;
    Rgb pal[7];
    int shade = ShadeSetting();

    if (ReadPalette(pal)) {
        if (shade < 0) {
            static const char kText[] = "<ControlOnForeground Value=\"#";
            size_t pos = xml.find(kText);
            Rgb text;
            if (pos != std::string::npos &&
                pos + sizeof(kText) - 1 + 6 <= xml.size() &&
                ParseHex6(xml.c_str() + pos + sizeof(kText) - 1, text)) {
                shade = PickReadableShade(pal, text);
            } else {
                shade = kBase;
            }
        }
        color = pal[shade];
    } else {
        // No palette: the base accent color, from wherever it can be read.
        COLORREF accent;
        if (!ReadAccentColor(&accent)) {
            return false;
        }
        color = {GetRValue(accent), GetGValue(accent), GetBValue(accent)};
    }

    wsprintfA(out, "%02x%02x%02x", color.r, color.g, color.b);
    return true;
}

bool HexEq(const char* a, const char* b) {
    for (int i = 0; i < 6; i++) {
        if (Lower(a[i]) != Lower(b[i])) {
            return false;
        }
    }
    return true;
}

std::vector<std::string> ExtraColors() {
    std::vector<std::string> result;
    PCWSTR s = Wh_GetStringSetting(L"abletonExtraColors");
    std::string cur;
    for (PCWSTR p = s;; p++) {
        WCHAR c = *p;
        if (c && c < 128 && IsHex((char)c)) {
            cur += Lower((char)c);
        } else if (!c || c == L',' || c == L';' || c == L' ') {
            if (cur.size() == 6) {
                result.push_back(cur);
            }
            cur.clear();
            if (!c) {
                break;
            }
        }
        // '#' and anything else are ignored.
    }
    Wh_FreeStringSetting(s);
    return result;
}

// Replaces every "#xxxxxx" (optionally followed by 2 alpha digits) whose RGB
// is one of the target colors with the accent, keeping any alpha. Returns the
// number of values replaced; `accentOut` receives the accent used.
int PatchTheme(std::string& xml, char accentOut[7]) {
    static const char kKey[] = "<ChosenDefault Value=\"#";
    size_t pos = xml.find(kKey);
    if (pos == std::string::npos) {
        return 0;
    }
    pos += sizeof(kKey) - 1;
    if (pos + 6 > xml.size()) {
        return 0;
    }

    std::vector<std::string> targets;
    targets.push_back(xml.substr(pos, 6));
    for (auto& c : ExtraColors()) {
        targets.push_back(c);
    }

    char accent[7];
    if (!GetAccentHex(xml, accent)) {
        return 0;
    }
    memcpy(accentOut, accent, 7);

    int count = 0;
    for (size_t i = 0; i + 7 < xml.size(); i++) {
        if (xml[i] != '#') {
            continue;
        }
        const char* p = xml.c_str() + i + 1;
        size_t end = i + 7;
        // Exactly 6 or 8 hex digits, followed by a quote.
        size_t n = 0;
        while (end + n < xml.size() && IsHex(xml[end + n])) {
            n++;
        }
        if (!((n == 0 || n == 2) && end + n < xml.size() &&
              xml[end + n] == '"')) {
            continue;
        }
        bool allHex = true;
        for (int k = 0; k < 6; k++) {
            if (!IsHex(p[k])) {
                allHex = false;
            }
        }
        if (!allHex) {
            continue;
        }
        for (auto& t : targets) {
            if (HexEq(p, t.c_str())) {
                xml.replace(i + 1, 6, accent, 6);
                count++;
                break;
            }
        }
    }
    return count;
}

// The patched copies, in the mod's storage folder.
std::wstring g_cacheDir;
std::mutex g_mutex;
bool g_initialized = false;

void CleanupCacheDir() {
    if (g_cacheDir.empty()) {
        return;
    }
    WIN32_FIND_DATA fd;
    HANDLE find = FindFirstFile((g_cacheDir + L"\\*.ask").c_str(), &fd);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            DeleteFile((g_cacheDir + L"\\" + fd.cFileName).c_str());
        } while (FindNextFile(find, &fd));
        FindClose(find);
    }
    RemoveDirectory(g_cacheDir.c_str());
}

using CreateFileW_t = decltype(&CreateFileW);
CreateFileW_t CreateFileW_Original;

using CreateFile2_t = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, DWORD, void*);
CreateFile2_t CreateFile2_Original;

bool EndsWithAsk(LPCWSTR path) {
    if (!path) {
        return false;
    }
    size_t len = wcslen(path);
    return len > 4 && _wcsicmp(path + len - 4, L".ask") == 0;
}

bool IsReadOnlyOpen(DWORD access, DWORD disposition) {
    const DWORD writeMask = GENERIC_WRITE | GENERIC_ALL | FILE_WRITE_DATA |
                            FILE_APPEND_DATA | DELETE;
    return disposition == OPEN_EXISTING && !(access & writeMask);
}

bool ShouldPatch(LPCWSTR path, DWORD access, DWORD disposition) {
    return g_settings.colorizeAbleton && EndsWithAsk(path) &&
           IsReadOnlyOpen(access, disposition) &&
           // Not a copy of ours.
           !(g_cacheDir.size() < wcslen(path) &&
             _wcsnicmp(path, g_cacheDir.c_str(), g_cacheDir.size()) == 0);
}

// Builds a patched copy of the theme and returns its path.
bool BuildPatchedTheme(LPCWSTR srcPath, std::wstring& outPath) {
    HANDLE h = CreateFileW_Original(srcPath, GENERIC_READ,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
                                    nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        return false;
    }

    LARGE_INTEGER size{};
    std::string xml;
    bool readOk = GetFileSizeEx(h, &size) && size.QuadPart > 0 &&
                  size.QuadPart < 16 * 1024 * 1024;
    if (readOk) {
        xml.resize((size_t)size.QuadPart);
        DWORD read = 0;
        readOk = ReadFile(h, xml.data(), (DWORD)xml.size(), &read, nullptr) &&
                 read == xml.size();
    }
    CloseHandle(h);
    if (!readOk || xml.find("<Theme>") == std::string::npos) {
        return false;
    }

    char accent[7] = "";
    int replaced = PatchTheme(xml, accent);
    if (replaced == 0) {
        return false;
    }

    SHCreateDirectoryEx(nullptr, g_cacheDir.c_str(), nullptr);

    PCWSTR name = wcsrchr(srcPath, L'\\');
    PCWSTR name2 = wcsrchr(srcPath, L'/');
    if (name2 > name) {
        name = name2;
    }
    outPath = g_cacheDir + L"\\" + (name ? name + 1 : srcPath);

    HANDLE out = CreateFileW_Original(outPath.c_str(), GENERIC_WRITE, 0,
                                      nullptr, CREATE_ALWAYS,
                                      FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD written = 0;
    bool ok =
        WriteFile(out, xml.data(), (DWORD)xml.size(), &written, nullptr) &&
        written == xml.size();
    CloseHandle(out);

    Wh_Log(L"Theme %s: %d values replaced with #%S -> %s", srcPath, replaced,
           accent, outPath.c_str());
    return ok;
}

HANDLE WINAPI CreateFileW_Hook(LPCWSTR lpFileName,
                               DWORD dwDesiredAccess,
                               DWORD dwShareMode,
                               LPSECURITY_ATTRIBUTES lpSecurityAttributes,
                               DWORD dwCreationDisposition,
                               DWORD dwFlagsAndAttributes,
                               HANDLE hTemplateFile) {
    if (ShouldPatch(lpFileName, dwDesiredAccess, dwCreationDisposition)) {
        std::lock_guard<std::mutex> lock(g_mutex);
        std::wstring patched;
        if (BuildPatchedTheme(lpFileName, patched)) {
            HANDLE h = CreateFileW_Original(
                patched.c_str(), dwDesiredAccess, dwShareMode,
                lpSecurityAttributes, dwCreationDisposition,
                dwFlagsAndAttributes, hTemplateFile);
            if (h != INVALID_HANDLE_VALUE) {
                return h;
            }
        }
    }
    return CreateFileW_Original(lpFileName, dwDesiredAccess, dwShareMode,
                                lpSecurityAttributes, dwCreationDisposition,
                                dwFlagsAndAttributes, hTemplateFile);
}

HANDLE WINAPI CreateFile2_Hook(LPCWSTR lpFileName,
                               DWORD dwDesiredAccess,
                               DWORD dwShareMode,
                               DWORD dwCreationDisposition,
                               void* pCreateExParams) {
    if (ShouldPatch(lpFileName, dwDesiredAccess, dwCreationDisposition)) {
        std::lock_guard<std::mutex> lock(g_mutex);
        std::wstring patched;
        if (BuildPatchedTheme(lpFileName, patched)) {
            HANDLE h = CreateFile2_Original(patched.c_str(), dwDesiredAccess,
                                            dwShareMode, dwCreationDisposition,
                                            pCreateExParams);
            if (h != INVALID_HANDLE_VALUE) {
                return h;
            }
        }
    }
    return CreateFile2_Original(lpFileName, dwDesiredAccess, dwShareMode,
                                dwCreationDisposition, pCreateExParams);
}

bool IsAbletonProcess(PCWSTR exeName) {
    constexpr std::wstring_view kPrefix = L"Ableton Live";
    size_t len = wcslen(exeName);
    return len > kPrefix.size() + 4 &&
           _wcsnicmp(exeName, kPrefix.data(), kPrefix.size()) == 0 &&
           _wcsicmp(exeName + len - 4, L".exe") == 0;
}

bool Init() {
    WCHAR storage[MAX_PATH];
    if (Wh_GetModStoragePath(storage, ARRAYSIZE(storage))) {
        g_cacheDir = storage;
    } else {
        GetTempPath(ARRAYSIZE(storage), storage);
        g_cacheDir = std::wstring(storage) + L"WindhawkAccentColorizer";
    }
    g_cacheDir += L"\\ableton-themes";

    HMODULE kernelBase = GetModuleHandle(L"kernelbase.dll");
    void* createFileW =
        kernelBase ? (void*)GetProcAddress(kernelBase, "CreateFileW") : nullptr;
    void* createFile2 =
        kernelBase ? (void*)GetProcAddress(kernelBase, "CreateFile2") : nullptr;
    if (!createFileW) {
        return false;
    }

    Wh_SetFunctionHook(createFileW, (void*)CreateFileW_Hook,
                       (void**)&CreateFileW_Original);
    if (createFile2) {
        Wh_SetFunctionHook(createFile2, (void*)CreateFile2_Hook,
                           (void**)&CreateFile2_Original);
    }
    g_initialized = true;
    return true;
}

void Uninit() {
    if (!g_initialized) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_mutex);
    CleanupCacheDir();
}

}  // namespace ableton

////////////////////////////////////////////////////////////////////////////////
// The UAC dialog (consent.exe)
//
// consent.exe runs as SYSTEM, and the accent color its XAML dialog gets from
// uxtheme isn't the user's. The functions it uses for the accent color are
// hooked to return the accent palette of the user signed in to the session.
// The hooks only look up a table filled in once at startup: if anything is
// missing, they return the original colors.

namespace uac {

// uxtheme's IMMERSIVE_COLOR_PREFERENCE, in the registry format (0xAABBGGRR).
struct ImmersiveColorPreference {
    DWORD start;
    DWORD accent;
};

using GetUserColorPreference_t =
    HRESULT(WINAPI*)(ImmersiveColorPreference* preference, BOOL forceReload);
GetUserColorPreference_t GetUserColorPreference_Original;

using GetColorFromPreference_t =
    DWORD(WINAPI*)(const ImmersiveColorPreference* preference,
                   int colorType,
                   BOOL noHighContrast,
                   int highContrastCacheMode);
GetColorFromPreference_t GetColorFromPreference_Original;

GetImmersiveColorFromColorSetEx_t GetImmersiveColorFromColorSetEx_Original;

// The user's colors, as 0xAABBGGRR. Filled in by Init, then only read.
bool g_valid = false;
DWORD g_startColor = 0;
DWORD g_accentColor = 0;
// AccentPalette order: Light3, Light2, Light1, Base, Dark1, Dark2, Dark3.
DWORD g_palette[7];
int g_accentTypes[7] = {-1, -1, -1, -1, -1, -1, -1};

std::atomic<int> g_logBudget = 40;

bool TakeLogBudget() {
    return g_logBudget.fetch_sub(1) > 0;
}

// Returns the palette index for an immersive color type, or -1.
int AccentIndex(int colorType) {
    for (int i = 0; i < 7; i++) {
        if (g_accentTypes[i] != -1 && g_accentTypes[i] == colorType) {
            return i;
        }
    }
    return -1;
}

HRESULT WINAPI GetUserColorPreference_Hook(ImmersiveColorPreference* preference,
                                           BOOL forceReload) {
    HRESULT hr = GetUserColorPreference_Original(preference, forceReload);
    if (SUCCEEDED(hr) && preference && g_valid) {
        if (TakeLogBudget()) {
            Wh_Log(L"GetUserColorPreference: %08X/%08X -> %08X/%08X",
                   preference->start, preference->accent, g_startColor,
                   g_accentColor);
        }
        preference->start = g_startColor;
        preference->accent = g_accentColor;
    }
    return hr;
}

DWORD WINAPI GetColorFromPreference_Hook(
    const ImmersiveColorPreference* preference,
    int colorType,
    BOOL noHighContrast,
    int highContrastCacheMode) {
    DWORD color = GetColorFromPreference_Original(
        preference, colorType, noHighContrast, highContrastCacheMode);
    int index = g_valid ? AccentIndex(colorType) : -1;
    if (index != -1) {
        if (TakeLogBudget()) {
            Wh_Log(L"GetColorFromPreference(%d): %08X -> %08X", colorType,
                   color, g_palette[index]);
        }
        return g_palette[index];
    }
    return color;
}

DWORD WINAPI GetImmersiveColorFromColorSetEx_Hook(UINT colorSet,
                                                  UINT colorType,
                                                  BOOL ignoreHighContrast,
                                                  UINT highContrastCacheMode) {
    DWORD color = GetImmersiveColorFromColorSetEx_Original(
        colorSet, colorType, ignoreHighContrast, highContrastCacheMode);
    int index = g_valid ? AccentIndex((int)colorType) : -1;
    if (index != -1) {
        if (TakeLogBudget()) {
            Wh_Log(L"GetImmersiveColorFromColorSetEx(%u, %u): %08X -> %08X",
                   colorSet, colorType, color, g_palette[index]);
        }
        return g_palette[index];
    }
    return color;
}

// Opens the Accent key of the user signed in to this session, which isn't
// the current user's (SYSTEM's) one.
HKEY OpenSessionUserAccentKey() {
    constexpr WCHAR kAccentKey[] =
        L"\\Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Accent";

    DWORD sessionId = 0;
    HANDLE token = nullptr;
    if (!ProcessIdToSessionId(GetCurrentProcessId(), &sessionId) ||
        !WTSQueryUserToken(sessionId, &token)) {
        Wh_Log(L"No user token for the session: %u", GetLastError());
        return nullptr;
    }

    HKEY key = nullptr;
    BYTE buffer[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE];
    DWORD size = sizeof(buffer);
    PWSTR sid = nullptr;
    if (GetTokenInformation(token, TokenUser, buffer, size, &size) &&
        ConvertSidToStringSid(reinterpret_cast<TOKEN_USER*>(buffer)->User.Sid,
                              &sid)) {
        std::wstring path = std::wstring(sid) + kAccentKey;
        if (RegOpenKeyEx(HKEY_USERS, path.c_str(), 0, KEY_READ, &key) !=
            ERROR_SUCCESS) {
            key = nullptr;
        }
        LocalFree(sid);
    }
    CloseHandle(token);
    return key;
}

bool ReadUserColors() {
    HKEY key = OpenSessionUserAccentKey();
    if (!key) {
        Wh_Log(L"The session user's accent colors couldn't be read");
        return false;
    }

    BYTE palette[32];
    DWORD size = sizeof(palette);
    DWORD start = 0, accent = 0;
    DWORD startSize = sizeof(start), accentSize = sizeof(accent);
    bool ok = RegGetValue(key, nullptr, L"AccentPalette", RRF_RT_REG_BINARY,
                          nullptr, palette, &size) == ERROR_SUCCESS &&
              size >= 28 &&
              RegGetValue(key, nullptr, L"StartColorMenu", RRF_RT_REG_DWORD,
                          nullptr, &start, &startSize) == ERROR_SUCCESS &&
              RegGetValue(key, nullptr, L"AccentColorMenu", RRF_RT_REG_DWORD,
                          nullptr, &accent, &accentSize) == ERROR_SUCCESS;
    RegCloseKey(key);
    if (!ok) {
        Wh_Log(L"The session user's accent values are missing");
        return false;
    }

    for (int i = 0; i < 7; i++) {
        BYTE r = palette[i * 4], g = palette[i * 4 + 1], b = palette[i * 4 + 2];
        g_palette[i] = 0xFF000000 | (b << 16) | (g << 8) | r;
    }
    g_startColor = start;
    g_accentColor = accent;
    return true;
}

bool Init() {
    if (!g_settings.colorizeUac) {
        return false;
    }

    // In high contrast, the dialog keeps the high contrast colors.
    if (IsHighContrast()) {
        Wh_Log(L"High contrast is on, the UAC dialog is left alone");
        return false;
    }

    if (!LoadImmersiveColorFunctions() || !ReadUserColors()) {
        return false;
    }

    static const PCWSTR kTypeNames[7] = {
        L"ImmersiveSystemAccentLight3", L"ImmersiveSystemAccentLight2",
        L"ImmersiveSystemAccentLight1", L"ImmersiveSystemAccent",
        L"ImmersiveSystemAccentDark1",  L"ImmersiveSystemAccentDark2",
        L"ImmersiveSystemAccentDark3"};
    for (int i = 0; i < 7; i++) {
        g_accentTypes[i] = pGetImmersiveColorTypeFromName(kTypeNames[i]);
    }

    HMODULE uxtheme = GetModuleHandle(L"uxtheme.dll");
    void* getUserColorPreference =
        uxtheme ? (void*)GetProcAddress(uxtheme, "GetUserColorPreference")
                : nullptr;
    void* getColorFromPreference =
        uxtheme ? (void*)GetProcAddress(uxtheme, "GetColorFromPreference")
                : nullptr;
    if (!getUserColorPreference || !getColorFromPreference) {
        Wh_Log(L"uxtheme color functions not found");
        return false;
    }

    g_valid = true;
    Wh_SetFunctionHook(getUserColorPreference,
                       (void*)GetUserColorPreference_Hook,
                       (void**)&GetUserColorPreference_Original);
    Wh_SetFunctionHook(getColorFromPreference,
                       (void*)GetColorFromPreference_Hook,
                       (void**)&GetColorFromPreference_Original);
    Wh_SetFunctionHook((void*)pGetImmersiveColorFromColorSetEx,
                       (void*)GetImmersiveColorFromColorSetEx_Hook,
                       (void**)&GetImmersiveColorFromColorSetEx_Original);

    Wh_Log(L"UAC dialog: accent %08X, start %08X, types %d..%d",
           g_accentColor, g_startColor, g_accentTypes[0], g_accentTypes[6]);
    return true;
}

}  // namespace uac

////////////////////////////////////////////////////////////////////////////////
// explorer.exe, Windhawk UI, Ableton Live and consent.exe callbacks (hybrid
// part of the tool mod)

BOOL Wh_ModInit() {
    LoadSettings();

    WCHAR exePath[MAX_PATH];
    DWORD len = GetModuleFileName(nullptr, exePath, ARRAYSIZE(exePath));
    if (!len || len == ARRAYSIZE(exePath)) {
        return FALSE;
    }
    PCWSTR exeName = wcsrchr(exePath, L'\\');
    exeName = exeName ? exeName + 1 : exePath;

    // The Windhawk window (Windhawk 2.x).
    if (_wcsicmp(exeName, L"windhawk-ui.exe") == 0) {
        return webview::Init();
    }

    if (ableton::IsAbletonProcess(exeName)) {
        return ableton::Init();
    }

    // The UAC dialog.
    if (_wcsicmp(exeName, L"consent.exe") == 0) {
        return uac::Init();
    }

    // explorer.exe, or the VSCodium-based mod editor of Windhawk.
    return redirect::Init();
}

void Wh_ModSettingsChanged() {
    LoadSettings();
}

void Wh_ModUninit() {
    ableton::Uninit();
}

////////////////////////////////////////////////////////////////////////////////
// Tool mod callbacks

BOOL WhTool_ModInit() {
    DetectWindowsVersion();
    LoadSettings();
    return TRUE;
}

void WhTool_ModEntryPoint() {
    HINSTANCE hInstance = GetModuleHandle(nullptr);

    WNDCLASSEX wcex{};
    wcex.cbSize = sizeof(wcex);
    wcex.lpfnWndProc = WndProc;
    wcex.hInstance = hInstance;
    wcex.lpszClassName = kWindowClass;
    if (!RegisterClassEx(&wcex)) {
        Wh_Log(L"RegisterClassEx failed: %u", GetLastError());
        return;
    }

    // A hidden top-level window (not message-only) so that it receives
    // broadcasts such as WM_DWMCOLORIZATIONCOLORCHANGED and WM_THEMECHANGED.
    g_hWnd = CreateWindowEx(0, kWindowClass, nullptr, 0, 0, 0, 0, 0, nullptr,
                            nullptr, hInstance, nullptr);
    if (!g_hWnd) {
        Wh_Log(L"CreateWindowEx failed: %u", GetLastError());
        return;
    }

    WTSRegisterSessionNotification(g_hWnd, NOTIFY_FOR_THIS_SESSION);

    ApplyAccentColorization(true);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

void WhTool_ModSettingsChanged(BOOL* bReload) {
    // Undo everything before the process restarts with the new settings, so
    // the new process captures the real original colors.
    RestoreAll();
    *bReload = TRUE;
}

void WhTool_ModUninit() {
    RestoreAll();
    if (g_hWnd) {
        PostMessage(g_hWnd, WM_CLOSE, 0, 0);
    }
}
