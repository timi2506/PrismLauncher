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
#pragma once

class QWidget;

namespace WinFluent {

/**
 * Returns true if running on Windows 11 (build 22000 or newer).
 */
bool isWindows11();

/**
 * Returns true if the OS supports System XAML Islands (Windows 10 1903+ / build 18362+).
 */
bool supportsXamlIslands();

/**
 * Returns true if the Windows system app theme is dark (or previewed as dark).
 */
bool isSystemDarkMode();

/**
 * Applies Windows 11 DWM Mica / Mica Alt backdrop, dark/light titlebar, and rounded
 * window corners to `window`, or dark/light titlebar + opaque fallback on Windows 10.
 * Returns true if translucent Mica backdrop was activated.
 */
bool applyWindowMica(QWidget* window, bool tabbedAlt = false);

/**
 * Removes Mica backdrop and translucent background attributes from `window`.
 */
void removeWindowMica(QWidget* window);

/**
 * Returns true if translucent Mica backdrop is currently active on `window`.
 */
bool isMicaActive(const QWidget* window);

}  // namespace WinFluent
