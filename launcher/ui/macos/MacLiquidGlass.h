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

#include <QColor>
#include <QList>
#include <QPixmap>
#include <QRect>
#include <QString>
#include <QStringList>
#include <functional>

class QMenu;
class QWidget;

namespace MacLiquidGlass {

enum class NativeButtonKind {
    GlassCircle,
    GlassCapsule,
    HexGlassProminent,
    StandardGlass,
    ProminentGlass,
};

struct NativeButtonSpec {
    QString id;
    NativeButtonKind kind = NativeButtonKind::GlassCircle;
    QRect rect;
    QString title;
    QString symbolName;
    QPixmap iconPixmap;
    QColor tint;
    QColor glyphColor;
    QString toolTip;
    bool enabled = true;
    bool visible = true;
    std::function<void()> onClick;
    QMenu* popupMenu = nullptr;
    bool popupMenuAbove = false;
};

struct NativeSegmentedSpec {
    QString id;
    QRect rect;
    QStringList labels;
    QList<bool> enabledSegments;
    int selectedIndex = 0;
    bool visible = true;
    std::function<void(int)> onSelect;
};

struct ToolbarCallbacks {
    std::function<void()> onNews;
    std::function<void()> onSettings;
    std::function<void()> onUpdate;
    std::function<void(bool)> onCatToggled;
    std::function<void()> onAddInstance;
    QMenu* helpMenu = nullptr;
    QMenu* foldersMenu = nullptr;
};

struct ConsoleToolbarCallbacks {
    std::function<void()> onHelp;
    std::function<void()> onLaunch;
    std::function<void()> onRestart;
    std::function<void()> onKill;
    QMenu* launchMenu = nullptr;
};

bool isAvailable();

void applyMainWindowGlass(QWidget* window, int sidebarWidth, bool darkMode = true);
void configureMainWindowToolbar(QWidget* window, const ToolbarCallbacks& callbacks);
void updateToolbarState(QWidget* window,
                        bool updateVisible,
                        bool updateEnabled,
                        bool catVisible,
                        bool catChecked,
                        const QString& newsTooltip);
void updateMainWindowLayout(QWidget* window, int sidebarWidth, const QList<NativeButtonSpec>& buttons);
void removeMainWindowGlass(QWidget* window);

void applySidebarWindowGlass(QWidget* window, int leftSidebarWidth, bool darkMode = true);
void updateSidebarWindowWidth(QWidget* window, int leftSidebarWidth);
void removeSidebarWindowGlass(QWidget* window);
void configureConsoleWindowToolbar(QWidget* window, const ConsoleToolbarCallbacks& callbacks);
void updateConsoleToolbarState(QWidget* window,
                               const QString& instanceName,
                               const QString& pageName,
                               bool running,
                               bool canLaunch,
                               bool canRestart);

void applyDialogGlass(QWidget* window, bool darkMode = true);
void updateWindowGlassControls(QWidget* topWindow,
                               const QList<NativeButtonSpec>& buttons,
                               const QList<NativeSegmentedSpec>& segmentedControls);
void updateWindowGlassButtons(QWidget* topWindow, const QList<NativeButtonSpec>& buttons);
void removeWindowGlassButtons(QWidget* topWindow);
bool isLiquidGlassManagedWindow(void* nsWindow);

}  // namespace MacLiquidGlass
