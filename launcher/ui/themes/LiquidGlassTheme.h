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

#include <QPalette>
#include <QString>

#include "ITheme.h"

class LiquidGlassTheme : public ITheme {
   public:
    explicit LiquidGlassTheme(QString systemStyle = QString(), QPalette systemPalette = QPalette())
        : m_systemStyle(std::move(systemStyle)), m_systemPalette(std::move(systemPalette))
    {}
    virtual ~LiquidGlassTheme() {}

    QString id() override;
    QString name() override;
    QString tooltip() override;
    QString qtTheme() override;
    bool hasStyleSheet() override;
    QString appStyleSheet() override;
    QPalette colorScheme() override;
    double fadeAmount() override;
    QColor fadeColor() override;

   private:
    QString m_systemStyle;
    QPalette m_systemPalette;
};
