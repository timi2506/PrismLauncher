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

#include <QAbstractButton>
#include <QPalette>
#include <QPointer>
#include <QString>
#include <QWidget>

class QLabel;
class QMenu;
class QPushButton;
class QToolButton;

namespace WinXamlIslands {
class MainCommandBarHost;
class ConsoleCommandBarHost;
}  // namespace WinXamlIslands

enum class ModernPlatformStyle {
    MacOS,
    Windows10,
    Windows11,
    LinuxNative,
};

ModernPlatformStyle activeModernPlatformStyle();
bool isWindowsModernStyle(ModernPlatformStyle style = activeModernPlatformStyle());
bool isModernDarkPalette(const QPalette& pal);

class ModernMainTopBar : public QWidget {
    Q_OBJECT

   public:
    explicit ModernMainTopBar(QWidget* parent = nullptr);

    void setHelpMenu(QMenu* menu);
    void setFoldersMenu(QMenu* menu);
    void setUpdateState(bool visible, bool enabled);
    void setCatState(bool visible, bool checked);
    void setNewsTooltip(const QString& text);

   signals:
    void newsClicked();
    void settingsClicked();
    void updateClicked();
    void catToggled(bool checked);
    void addInstanceClicked();

   protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

   private:
    void refreshLinuxIcons();

    WinXamlIslands::MainCommandBarHost* m_xamlHost = nullptr;
    QPointer<QMenu> m_helpMenu;
    QPointer<QMenu> m_foldersMenu;

    // Qt native / CommandBar controls (Linux native HeaderBar or Windows Qt fallback)
    QAbstractButton* m_addBtn = nullptr;
    QAbstractButton* m_foldersBtn = nullptr;
    QAbstractButton* m_settingsBtn = nullptr;
    QAbstractButton* m_newsBtn = nullptr;
    QAbstractButton* m_updateBtn = nullptr;
    QAbstractButton* m_catBtn = nullptr;
    QAbstractButton* m_helpBtn = nullptr;
};

class ModernConsoleTopBar : public QWidget {
    Q_OBJECT

   public:
    explicit ModernConsoleTopBar(QWidget* parent = nullptr);

    void setLaunchMenu(QMenu* menu);
    void updateState(const QString& instanceName, const QString& pageName, bool running, bool canLaunch, bool canRestart);

   signals:
    void helpRequested();
    void launchRequested();
    void restartRequested();
    void killRequested();

   protected:
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    void refreshColors();

    WinXamlIslands::ConsoleCommandBarHost* m_xamlHost = nullptr;
    QPointer<QMenu> m_launchMenu;

    QLabel* m_titleLabel = nullptr;
    QLabel* m_subtitleLabel = nullptr;
    QWidget* m_launchContainer = nullptr;
    QAbstractButton* m_launchBtn = nullptr;
    QToolButton* m_linuxLaunchBtn = nullptr;
    QAbstractButton* m_killBtn = nullptr;
    QAbstractButton* m_helpBtn = nullptr;
    bool m_isRunning = false;
};
