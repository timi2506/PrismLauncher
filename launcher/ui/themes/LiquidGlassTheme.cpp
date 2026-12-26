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
#include "LiquidGlassTheme.h"

#include <QObject>

QString LiquidGlassTheme::id()
{
    return QStringLiteral("liquid_glass");
}

QString LiquidGlassTheme::name()
{
    return QObject::tr("macOS but Better");
}

QString LiquidGlassTheme::tooltip()
{
    return QObject::tr("Modern native macOS theme with Liquid Glass on macOS 26+ and translucent materials on earlier macOS versions");
}

QString LiquidGlassTheme::qtTheme()
{
    return QStringLiteral("macos");
}

QPalette LiquidGlassTheme::colorScheme()
{
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(28, 28, 30));
    palette.setColor(QPalette::WindowText, QColor(242, 242, 247));
    palette.setColor(QPalette::Base, QColor(34, 34, 38));
    palette.setColor(QPalette::AlternateBase, QColor(42, 42, 47));
    palette.setColor(QPalette::ToolTipBase, QColor(36, 36, 40));
    palette.setColor(QPalette::ToolTipText, QColor(242, 242, 247));
    palette.setColor(QPalette::Text, QColor(242, 242, 247));
    palette.setColor(QPalette::Button, QColor(44, 44, 48));
    palette.setColor(QPalette::ButtonText, QColor(242, 242, 247));
    palette.setColor(QPalette::BrightText, QColor(255, 91, 91));
    palette.setColor(QPalette::Link, QColor(146, 227, 88));
    palette.setColor(QPalette::Highlight, QColor(146, 227, 88));
    palette.setColor(QPalette::HighlightedText, QColor(20, 24, 16));
    palette.setColor(QPalette::PlaceholderText, QColor(142, 142, 147));
    return fadeInactive(palette, fadeAmount(), fadeColor());
}

double LiquidGlassTheme::fadeAmount()
{
    return 0.45;
}

QColor LiquidGlassTheme::fadeColor()
{
    return QColor(40, 40, 44);
}

bool LiquidGlassTheme::hasStyleSheet()
{
    return true;
}

QString LiquidGlassTheme::appStyleSheet()
{
    return QStringLiteral(R"QSS(
        QToolTip {
            background-color: rgba(32, 32, 36, 245);
            color: #F2F2F7;
            border: 1px solid rgba(255, 255, 255, 35);
            border-radius: 7px;
            padding: 5px 9px;
        }
        QDialog, QWizard {
            background-color: #1C1C1E;
            color: #F2F2F7;
        }
        QPushButton {
            background-color: rgba(255, 255, 255, 18);
            border: 1px solid rgba(255, 255, 255, 24);
            border-radius: 8px;
            padding: 6px 14px;
            color: #F2F2F7;
        }
        QPushButton:hover {
            background-color: rgba(255, 255, 255, 28);
            border-color: rgba(255, 255, 255, 40);
        }
        QPushButton:pressed {
            background-color: rgba(255, 255, 255, 38);
        }
        QPushButton:default {
            background-color: #92E358;
            border-color: #A6EE72;
            color: #141810;
            font-weight: 600;
        }
        QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QComboBox {
            background-color: rgba(255, 255, 255, 12);
            border: 1px solid rgba(255, 255, 255, 22);
            border-radius: 7px;
            padding: 4px 8px;
            color: #F2F2F7;
            selection-background-color: #92E358;
            selection-color: #141810;
        }
        QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QComboBox:focus {
            border-color: rgba(146, 227, 88, 190);
        }
        QTabWidget::pane {
            border: 1px solid rgba(255, 255, 255, 16);
            border-radius: 10px;
            background-color: rgba(255, 255, 255, 5);
        }
        QScrollBar:vertical {
            background: transparent;
            width: 8px;
            margin: 4px 2px 4px 0px;
        }
        QScrollBar::handle:vertical {
            background: rgba(255, 255, 255, 55);
            border-radius: 3px;
            min-height: 28px;
        }
        QScrollBar::handle:vertical:hover {
            background: rgba(255, 255, 255, 95);
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: transparent;
            height: 0px;
        }
        QScrollBar:horizontal {
            background: transparent;
            height: 8px;
            margin: 0px 4px 2px 4px;
        }
        QScrollBar::handle:horizontal {
            background: rgba(255, 255, 255, 55);
            border-radius: 3px;
            min-width: 28px;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
        QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
            background: transparent;
            width: 0px;
        }
    )QSS");
}
