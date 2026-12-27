// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Prism Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "WinFluent.h"

#include <QVariant>
#include <QWidget>

#ifdef Q_OS_WIN

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <dwmapi.h>
#include <windows.h>

namespace {

constexpr DWORD kDwmwaUseImmersiveDarkModeLegacy = 19;
constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
constexpr DWORD kDwmwaWindowCornerPreference = 33;
constexpr DWORD kDwmwaBorderColor = 34;
constexpr DWORD kDwmwaSystemBackdropType = 38;
constexpr DWORD kDwmwaMicaEffect = 1029;

constexpr int kDwmWcpRound = 2;
constexpr int kDwmSbtNone = 1;
constexpr int kDwmSbtMainWindow = 2;
constexpr int kDwmSbtTabbedWindow = 4;

struct PrismMargins {
    int cxLeftWidth;
    int cxRightWidth;
    int cyTopHeight;
    int cyBottomHeight;
};

struct PrismRtlOsVersionInfoW {
    ULONG dwOSVersionInfoSize;
    ULONG dwMajorVersion;
    ULONG dwMinorVersion;
    ULONG dwBuildNumber;
    ULONG dwPlatformId;
    WCHAR szCSDVersion[128];
};

using PfnDwmSetWindowAttribute = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
using PfnDwmExtendFrameIntoClientArea = HRESULT(WINAPI*)(HWND, const PrismMargins*);
using PfnRtlGetVersion = LONG(WINAPI*)(PrismRtlOsVersionInfoW*);

DWORD windowsBuildNumber()
{
    static DWORD s_build = []() -> DWORD {
        HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        if (!ntdll) {
            return 0;
        }
        auto rtlGetVersion = reinterpret_cast<PfnRtlGetVersion>(reinterpret_cast<void*>(GetProcAddress(ntdll, "RtlGetVersion")));
        if (!rtlGetVersion) {
            return 0;
        }
        PrismRtlOsVersionInfoW info{};
        info.dwOSVersionInfoSize = sizeof(info);
        if (rtlGetVersion(&info) == 0 && info.dwMajorVersion >= 10) {
            return info.dwBuildNumber;
        }
        return 0;
    }();
    return s_build;
}

bool loadDwmProcs(PfnDwmSetWindowAttribute& setAttr, PfnDwmExtendFrameIntoClientArea& extendFrame)
{
    HMODULE dwm = GetModuleHandleW(L"dwmapi.dll");
    if (!dwm) {
        dwm = LoadLibraryW(L"dwmapi.dll");
    }
    if (!dwm) {
        return false;
    }
    setAttr = reinterpret_cast<PfnDwmSetWindowAttribute>(reinterpret_cast<void*>(GetProcAddress(dwm, "DwmSetWindowAttribute")));
    extendFrame =
        reinterpret_cast<PfnDwmExtendFrameIntoClientArea>(reinterpret_cast<void*>(GetProcAddress(dwm, "DwmExtendFrameIntoClientArea")));
    return setAttr != nullptr;
}

}  // namespace

namespace WinFluent {

bool isWindows11()
{
    return windowsBuildNumber() >= 22000;
}

bool supportsXamlIslands()
{
    return windowsBuildNumber() >= 18362;
}

bool isSystemDarkMode()
{
    DWORD value = 0;
    DWORD size = sizeof(value);
    const LONG res = RegGetValueW(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme",
        RRF_RT_REG_DWORD,
        nullptr,
        &value,
        &size);
    if (res == ERROR_SUCCESS) {
        return value == 0;
    }
    return true;
}

bool applyWindowMica(QWidget* window, bool tabbedAlt)
{
    if (!window) {
        return false;
    }

    HWND hwnd = reinterpret_cast<HWND>(window->winId());
    if (!hwnd) {
        return false;
    }

    PfnDwmSetWindowAttribute setAttr = nullptr;
    PfnDwmExtendFrameIntoClientArea extendFrame = nullptr;
    if (!loadDwmProcs(setAttr, extendFrame)) {
        window->setProperty("prismWinMicaActive", false);
        return false;
    }

    const bool dark = isSystemDarkMode();
    BOOL darkMode = dark ? TRUE : FALSE;
    if (FAILED(setAttr(hwnd, kDwmwaUseImmersiveDarkMode, &darkMode, sizeof(darkMode)))) {
        setAttr(hwnd, kDwmwaUseImmersiveDarkModeLegacy, &darkMode, sizeof(darkMode));
    }

    const DWORD build = windowsBuildNumber();
    bool micaActive = false;

    if (build >= 22000) {
        int cornerPref = kDwmWcpRound;
        setAttr(hwnd, kDwmwaWindowCornerPreference, &cornerPref, sizeof(cornerPref));

        COLORREF borderColor = dark ? 0x003C3838 : 0x00D8D8D8;  // subtle elevation border (0x00BBGGRR)
        setAttr(hwnd, kDwmwaBorderColor, &borderColor, sizeof(borderColor));

        if (extendFrame) {
            const PrismMargins margins{-1, -1, -1, -1};
            extendFrame(hwnd, &margins);
        }

        if (build >= 22621) {
            int backdropType = tabbedAlt ? kDwmSbtTabbedWindow : kDwmSbtMainWindow;
            micaActive = SUCCEEDED(setAttr(hwnd, kDwmwaSystemBackdropType, &backdropType, sizeof(backdropType)));
        } else {
            BOOL enableMica = TRUE;
            micaActive = SUCCEEDED(setAttr(hwnd, kDwmwaMicaEffect, &enableMica, sizeof(enableMica)));
        }
    }

    window->setAttribute(Qt::WA_TranslucentBackground, micaActive);
    window->setProperty("prismWinMicaActive", micaActive);
    window->update();
    return micaActive;
}

void removeWindowMica(QWidget* window)
{
    if (!window) {
        return;
    }

    window->setProperty("prismWinMicaActive", false);
    window->setAttribute(Qt::WA_TranslucentBackground, false);

    HWND hwnd = reinterpret_cast<HWND>(window->winId());
    if (!hwnd) {
        return;
    }

    PfnDwmSetWindowAttribute setAttr = nullptr;
    PfnDwmExtendFrameIntoClientArea extendFrame = nullptr;
    if (loadDwmProcs(setAttr, extendFrame)) {
        const DWORD build = windowsBuildNumber();
        if (build >= 22621) {
            int none = kDwmSbtNone;
            setAttr(hwnd, kDwmwaSystemBackdropType, &none, sizeof(none));
        } else if (build >= 22000) {
            BOOL disableMica = FALSE;
            setAttr(hwnd, kDwmwaMicaEffect, &disableMica, sizeof(disableMica));
        }
        if (extendFrame) {
            const PrismMargins margins{0, 0, 0, 0};
            extendFrame(hwnd, &margins);
        }
    }
    window->update();
}

bool isMicaActive(const QWidget* window)
{
    return window && window->property("prismWinMicaActive").toBool();
}

}  // namespace WinFluent

#else

namespace WinFluent {

bool isWindows11()
{
    return false;
}

bool supportsXamlIslands()
{
    return false;
}

bool isSystemDarkMode()
{
    return qgetenv("PRISM_MODERN_LIGHT").trimmed() != "1";
}

bool applyWindowMica(QWidget* window, bool)
{
    if (window) {
        window->setProperty("prismWinMicaActive", false);
    }
    return false;
}

void removeWindowMica(QWidget* window)
{
    if (window) {
        window->setProperty("prismWinMicaActive", false);
    }
}

bool isMicaActive(const QWidget* window)
{
    return window && window->property("prismWinMicaActive").toBool();
}

}  // namespace WinFluent

#endif
