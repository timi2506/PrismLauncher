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

#include <QObject>
#include <QPointer>
#include <QSet>

class QAbstractButton;
class QTabBar;
class QWidget;

class MacLiquidGlassButtonManager : public QObject {
    Q_OBJECT

   public:
    static MacLiquidGlassButtonManager* instance();

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    explicit MacLiquidGlassButtonManager(QObject* parent = nullptr);
    void scheduleSync(QWidget* topWindow);
    void syncWindow(QWidget* topWindow);
    static bool isEligibleButton(QAbstractButton* btn);

    bool m_enabled = false;
    QSet<QWidget*> m_pendingWindows;
    QSet<QWidget*> m_trackedWindows;
    QSet<QAbstractButton*> m_managedButtons;
    QSet<QTabBar*> m_managedTabBars;
};
