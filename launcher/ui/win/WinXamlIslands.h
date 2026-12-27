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

#include <QPoint>
#include <QString>
#include <QWidget>
#include <functional>

namespace WinXamlIslands {

bool isAvailable();

struct MainCommandBarCallbacks {
    std::function<void()> onAddInstance;
    std::function<void()> onSettings;
    std::function<void()> onNews;
    std::function<void()> onUpdate;
    std::function<void(bool)> onCatToggled;
    std::function<void(QPoint globalPos)> onFolders;
    std::function<void(QPoint globalPos)> onHelp;
};

class MainCommandBarHost : public QWidget {
    Q_OBJECT

   public:
    using QWidget::QWidget;
    ~MainCommandBarHost() override = default;

    virtual void setUpdateState(bool visible, bool enabled) = 0;
    virtual void setCatState(bool visible, bool checked) = 0;
    virtual void setNewsTooltip(const QString& text) = 0;
    virtual void syncSystemTheme() = 0;
};

struct ConsoleCommandBarCallbacks {
    std::function<void()> onLaunch;
    std::function<void()> onRestart;
    std::function<void()> onKill;
    std::function<void()> onHelp;
    std::function<void(QPoint globalPos)> onLaunchMenu;
};

class ConsoleCommandBarHost : public QWidget {
    Q_OBJECT

   public:
    using QWidget::QWidget;
    ~ConsoleCommandBarHost() override = default;

    virtual void updateState(const QString& instanceName, const QString& pageName, bool running, bool canLaunch, bool canRestart) = 0;
    virtual void syncSystemTheme() = 0;
};

MainCommandBarHost* createMainCommandBar(const MainCommandBarCallbacks& callbacks, QWidget* parent = nullptr);
ConsoleCommandBarHost* createConsoleCommandBar(const ConsoleCommandBarCallbacks& callbacks, QWidget* parent = nullptr);

}  // namespace WinXamlIslands
