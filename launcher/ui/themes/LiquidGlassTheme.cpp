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

#include <QGuiApplication>
#include <QObject>
#include <QStyleFactory>
#include <QStyleHints>

#include "ui/modern/ModernChromeWidgets.h"
#ifdef Q_OS_WIN
#include "ui/win/WinFluent.h"
#endif

namespace {

bool windowsDarkMode()
{
#ifdef Q_OS_WIN
    return WinFluent::isSystemDarkMode();
#else
    return qgetenv("PRISM_MODERN_LIGHT").trimmed() != "1";
#endif
}

bool linuxDarkMode(const QPalette& systemPalette)
{
    if (qgetenv("PRISM_MODERN_LIGHT").trimmed() == "1") {
        return false;
    }
    if (qgetenv("PRISM_MODERN_DARK").trimmed() == "1") {
        return true;
    }
    if (auto* hints = QGuiApplication::styleHints()) {
        if (hints->colorScheme() == Qt::ColorScheme::Dark) {
            return true;
        }
        if (hints->colorScheme() == Qt::ColorScheme::Light) {
            return false;
        }
    }
    return systemPalette.color(QPalette::Window).lightness() < 128;
}

bool isLinuxNativeDesktopStyle(const QString& styleName)
{
    if (styleName.isEmpty()) {
        return false;
    }
    return styleName.compare(QStringLiteral("fusion"), Qt::CaseInsensitive) != 0 &&
           styleName.compare(QStringLiteral("windows"), Qt::CaseInsensitive) != 0 &&
           styleName.compare(QStringLiteral("macos"), Qt::CaseInsensitive) != 0;
}

}  // namespace

QString LiquidGlassTheme::id()
{
    return QStringLiteral("liquid_glass");
}

QString LiquidGlassTheme::name()
{
#if defined(Q_OS_MACOS)
    return QObject::tr("macOS but Better");
#elif defined(Q_OS_WIN)
    return QObject::tr("Windows but Better");
#else
    return QObject::tr("Linux but Better");
#endif
}

QString LiquidGlassTheme::tooltip()
{
#if defined(Q_OS_MACOS)
    return QObject::tr("Modern native macOS theme with Liquid Glass on macOS 26+ and translucent materials on earlier macOS versions");
#elif defined(Q_OS_WIN)
    return QObject::tr("Native Windows 10/11 theme with CommandBar, System XAML Islands, and Windows 11 Mica");
#else
    return QObject::tr("Native Linux theme following your system desktop style with HeaderBar + SplitView layout");
#endif
}

QString LiquidGlassTheme::qtTheme()
{
    const ModernPlatformStyle style = activeModernPlatformStyle();
    if (style == ModernPlatformStyle::MacOS) {
        return QStringLiteral("macos");
    }
    if (style == ModernPlatformStyle::Windows11) {
        if (QStyleFactory::keys().contains(QStringLiteral("windows11"), Qt::CaseInsensitive)) {
            return QStringLiteral("windows11");
        }
        return QStringLiteral("Fusion");
    }
    if (style == ModernPlatformStyle::Windows10) {
        if (!windowsDarkMode() && QStyleFactory::keys().contains(QStringLiteral("windowsvista"), Qt::CaseInsensitive)) {
            return QStringLiteral("windowsvista");
        }
        return QStringLiteral("Fusion");
    }
    return isLinuxNativeDesktopStyle(m_systemStyle) ? m_systemStyle : QStringLiteral("Fusion");
}

QPalette LiquidGlassTheme::colorScheme()
{
    const ModernPlatformStyle style = activeModernPlatformStyle();
    if (style == ModernPlatformStyle::LinuxNative) {
        if (isLinuxNativeDesktopStyle(m_systemStyle)) {
            return m_systemPalette;
        }
        const bool dark = linuxDarkMode(m_systemPalette);
        QPalette palette;
        if (dark) {
            // Libadwaita Dark
            palette.setColor(QPalette::Window, QColor(48, 48, 48));
            palette.setColor(QPalette::WindowText, QColor(242, 242, 245));
            palette.setColor(QPalette::Base, QColor(30, 30, 30));
            palette.setColor(QPalette::AlternateBase, QColor(40, 40, 40));
            palette.setColor(QPalette::ToolTipBase, QColor(36, 36, 38));
            palette.setColor(QPalette::ToolTipText, QColor(242, 242, 245));
            palette.setColor(QPalette::Text, QColor(242, 242, 245));
            palette.setColor(QPalette::Button, QColor(58, 58, 60));
            palette.setColor(QPalette::ButtonText, QColor(242, 242, 245));
            palette.setColor(QPalette::BrightText, QColor(255, 91, 91));
            palette.setColor(QPalette::Link, QColor(146, 227, 88));
            palette.setColor(QPalette::Highlight, QColor(146, 227, 88));
            palette.setColor(QPalette::HighlightedText, QColor(20, 24, 16));
            palette.setColor(QPalette::PlaceholderText, QColor(154, 153, 150));
            palette.setColor(QPalette::Mid, QColor(68, 68, 72));
            return fadeInactive(palette, 0.40, QColor(42, 42, 44));
        } else {
            // Libadwaita Light
            palette.setColor(QPalette::Window, QColor(235, 235, 235));
            palette.setColor(QPalette::WindowText, QColor(46, 52, 54));
            palette.setColor(QPalette::Base, QColor(255, 255, 255));
            palette.setColor(QPalette::AlternateBase, QColor(246, 246, 246));
            palette.setColor(QPalette::ToolTipBase, QColor(255, 255, 255));
            palette.setColor(QPalette::ToolTipText, QColor(46, 52, 54));
            palette.setColor(QPalette::Text, QColor(46, 52, 54));
            palette.setColor(QPalette::Button, QColor(242, 242, 242));
            palette.setColor(QPalette::ButtonText, QColor(46, 52, 54));
            palette.setColor(QPalette::BrightText, QColor(224, 27, 36));
            palette.setColor(QPalette::Link, QColor(52, 132, 22));
            palette.setColor(QPalette::Highlight, QColor(146, 227, 88));
            palette.setColor(QPalette::HighlightedText, QColor(20, 24, 16));
            palette.setColor(QPalette::PlaceholderText, QColor(119, 118, 123));
            palette.setColor(QPalette::Mid, QColor(210, 210, 214));
            return fadeInactive(palette, 0.35, QColor(238, 238, 240));
        }
    }

    if (isWindowsModernStyle(style)) {
        const bool dark = windowsDarkMode();
        const bool win11 = (style == ModernPlatformStyle::Windows11);
        QPalette palette;
        if (dark) {
            palette.setColor(QPalette::Window, win11 ? QColor(32, 32, 32) : QColor(31, 31, 31));
            palette.setColor(QPalette::WindowText, QColor(245, 245, 247));
            palette.setColor(QPalette::Base, win11 ? QColor(39, 39, 39) : QColor(43, 43, 43));
            palette.setColor(QPalette::AlternateBase, win11 ? QColor(46, 46, 48) : QColor(50, 50, 50));
            palette.setColor(QPalette::ToolTipBase, QColor(44, 44, 46));
            palette.setColor(QPalette::ToolTipText, QColor(245, 245, 247));
            palette.setColor(QPalette::Text, QColor(245, 245, 247));
            palette.setColor(QPalette::Button, win11 ? QColor(50, 50, 52) : QColor(51, 51, 51));
            palette.setColor(QPalette::ButtonText, QColor(245, 245, 247));
            palette.setColor(QPalette::BrightText, QColor(255, 91, 91));
            palette.setColor(QPalette::Link, QColor(146, 227, 88));
            palette.setColor(QPalette::Highlight, QColor(146, 227, 88));
            palette.setColor(QPalette::HighlightedText, QColor(20, 24, 16));
            palette.setColor(QPalette::PlaceholderText, QColor(150, 150, 156));
            palette.setColor(QPalette::Mid, QColor(64, 64, 68));
            return fadeInactive(palette, 0.40, QColor(38, 38, 40));
        } else {
            palette.setColor(QPalette::Window, win11 ? QColor(243, 243, 243) : QColor(230, 230, 230));
            palette.setColor(QPalette::WindowText, QColor(26, 26, 26));
            palette.setColor(QPalette::Base, QColor(255, 255, 255));
            palette.setColor(QPalette::AlternateBase, QColor(246, 246, 246));
            palette.setColor(QPalette::ToolTipBase, QColor(255, 255, 255));
            palette.setColor(QPalette::ToolTipText, QColor(26, 26, 26));
            palette.setColor(QPalette::Text, QColor(26, 26, 26));
            palette.setColor(QPalette::Button, QColor(251, 251, 251));
            palette.setColor(QPalette::ButtonText, QColor(26, 26, 26));
            palette.setColor(QPalette::BrightText, QColor(196, 43, 43));
            palette.setColor(QPalette::Link, QColor(52, 132, 22));
            palette.setColor(QPalette::Highlight, QColor(146, 227, 88));
            palette.setColor(QPalette::HighlightedText, QColor(20, 24, 16));
            palette.setColor(QPalette::PlaceholderText, QColor(115, 115, 120));
            palette.setColor(QPalette::Mid, QColor(210, 210, 214));
            return fadeInactive(palette, 0.35, QColor(238, 238, 240));
        }
    }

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
    return !appStyleSheet().isEmpty();
}

QString LiquidGlassTheme::appStyleSheet()
{
    const ModernPlatformStyle style = activeModernPlatformStyle();
    if (style == ModernPlatformStyle::LinuxNative) {
        if (isLinuxNativeDesktopStyle(m_systemStyle)) {
            return QString();
        }
        if (linuxDarkMode(m_systemPalette)) {
            return QStringLiteral(R"QSS(
                QToolTip {
                    background-color: #242428;
                    color: #F2F2F5;
                    border: 1px solid rgba(255, 255, 255, 28);
                    border-radius: 8px;
                    padding: 5px 9px;
                }
                QDialog, QWizard { background-color: #242424; color: #F2F2F5; }
                QMenu {
                    background-color: #2E2E32;
                    color: #F2F2F5;
                    border: 1px solid rgba(255, 255, 255, 26);
                    border-radius: 12px;
                    padding: 6px;
                }
                QMenu::item { padding: 6px 24px 6px 12px; border-radius: 7px; }
                QMenu::item:selected { background-color: rgba(255, 255, 255, 24); }
                QMenu::separator { height: 1px; background: rgba(255, 255, 255, 18); margin: 4px 8px; }
                QPushButton {
                    background-color: rgba(255, 255, 255, 20);
                    border: 1px solid rgba(255, 255, 255, 20);
                    border-radius: 8px;
                    padding: 6px 14px;
                    color: #F2F2F5;
                    font-weight: 500;
                }
                QPushButton:hover { background-color: rgba(255, 255, 255, 30); }
                QPushButton:pressed { background-color: rgba(255, 255, 255, 42); }
                QPushButton:default {
                    background-color: #92E358;
                    border-color: #A6EE72;
                    color: #141810;
                    font-weight: 600;
                }
                QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QComboBox {
                    background-color: rgba(255, 255, 255, 14);
                    border: 1px solid rgba(255, 255, 255, 22);
                    border-radius: 8px;
                    padding: 5px 9px;
                    color: #F2F2F5;
                    selection-background-color: #92E358;
                    selection-color: #141810;
                }
                QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus {
                    border: 1.5px solid #92E358;
                }
                QTabWidget::pane {
                    border: 1px solid rgba(255, 255, 255, 18);
                    border-radius: 10px;
                    background-color: rgba(255, 255, 255, 6);
                }
                QTabBar::tab { background: transparent; color: #B4B4BC; padding: 6px 14px; margin: 2px 3px 4px 3px; border-radius: 8px; }
                QTabBar::tab:hover { background: rgba(255, 255, 255, 16); color: #F2F2F5; }
                QTabBar::tab:selected { background: rgba(255, 255, 255, 28); color: #FFFFFF; font-weight: 600; }
                QScrollBar:vertical { background: transparent; width: 6px; margin: 4px 2px 4px 0px; }
                QScrollBar::handle:vertical { background: rgba(255, 255, 255, 60); border-radius: 3px; min-height: 28px; }
                QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
                QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; height: 0px; }
            )QSS");
        }
        return QStringLiteral(R"QSS(
            QToolTip {
                background-color: #FFFFFF;
                color: #2E3436;
                border: 1px solid rgba(0, 0, 0, 32);
                border-radius: 8px;
                padding: 5px 9px;
            }
            QDialog, QWizard { background-color: #FAFAFA; color: #2E3436; }
            QMenu {
                background-color: #FFFFFF;
                color: #2E3436;
                border: 1px solid rgba(0, 0, 0, 26);
                border-radius: 12px;
                padding: 6px;
            }
            QMenu::item { padding: 6px 24px 6px 12px; border-radius: 7px; }
            QMenu::item:selected { background-color: rgba(0, 0, 0, 16); }
            QMenu::separator { height: 1px; background: rgba(0, 0, 0, 18); margin: 4px 8px; }
            QPushButton {
                background-color: rgba(0, 0, 0, 14);
                border: 1px solid rgba(0, 0, 0, 24);
                border-radius: 8px;
                padding: 6px 14px;
                color: #2E3436;
                font-weight: 500;
            }
            QPushButton:hover { background-color: rgba(0, 0, 0, 22); }
            QPushButton:pressed { background-color: rgba(0, 0, 0, 32); }
            QPushButton:default {
                background-color: #3F8C18;
                border-color: #3F8C18;
                color: #FFFFFF;
                font-weight: 600;
            }
            QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QComboBox {
                background-color: #FFFFFF;
                border: 1px solid rgba(0, 0, 0, 28);
                border-radius: 8px;
                padding: 5px 9px;
                color: #2E3436;
                selection-background-color: #92E358;
                selection-color: #141810;
            }
            QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus {
                border: 1.5px solid #3F8C18;
            }
            QTabWidget::pane {
                border: 1px solid rgba(0, 0, 0, 20);
                border-radius: 10px;
                background-color: #FFFFFF;
            }
            QTabBar::tab { background: transparent; color: #5C5C62; padding: 6px 14px; margin: 2px 3px 4px 3px; border-radius: 8px; }
            QTabBar::tab:hover { background: rgba(0, 0, 0, 14); color: #2E3436; }
            QTabBar::tab:selected { background: rgba(0, 0, 0, 20); color: #1E1E22; font-weight: 600; }
            QScrollBar:vertical { background: transparent; width: 6px; margin: 4px 2px 4px 0px; }
            QScrollBar::handle:vertical { background: rgba(0, 0, 0, 60); border-radius: 3px; min-height: 28px; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
            QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; height: 0px; }
        )QSS");
    }

    if (style == ModernPlatformStyle::Windows11) {
        if (qtTheme().compare(QStringLiteral("windows11"), Qt::CaseInsensitive) == 0) {
            return QString();
        }
        const bool dark = windowsDarkMode();
        if (dark) {
            return QStringLiteral(R"QSS(
                QToolTip {
                    background-color: #2B2B2E;
                    color: #F5F5F7;
                    border: 1px solid rgba(255, 255, 255, 28);
                    border-radius: 6px;
                    padding: 5px 9px;
                }
                QDialog, QWizard { background-color: #202020; color: #F5F5F7; }
                QMenu {
                    background-color: #2C2C2E;
                    color: #F5F5F7;
                    border: 1px solid rgba(255, 255, 255, 26);
                    border-radius: 8px;
                    padding: 4px;
                }
                QMenu::item { padding: 6px 24px 6px 12px; border-radius: 4px; }
                QMenu::item:selected { background-color: rgba(255, 255, 255, 22); }
                QMenu::separator { height: 1px; background: rgba(255, 255, 255, 18); margin: 4px 8px; }
                QPushButton {
                    background-color: rgba(255, 255, 255, 15);
                    border: 1px solid rgba(255, 255, 255, 24);
                    border-top-color: rgba(255, 255, 255, 34);
                    border-radius: 4px;
                    padding: 5px 14px;
                    color: #F5F5F7;
                }
                QPushButton:hover { background-color: rgba(255, 255, 255, 24); }
                QPushButton:pressed { background-color: rgba(255, 255, 255, 10); color: #D2D2D8; }
                QPushButton:default {
                    background-color: #92E358;
                    border: 1px solid #A6EE72;
                    color: #141810;
                    font-weight: 600;
                }
                QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QComboBox {
                    background-color: rgba(255, 255, 255, 11);
                    border: 1px solid rgba(255, 255, 255, 20);
                    border-bottom: 1px solid rgba(255, 255, 255, 65);
                    border-radius: 4px;
                    padding: 4px 8px;
                    color: #F5F5F7;
                    selection-background-color: #92E358;
                    selection-color: #141810;
                }
                QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus {
                    background-color: rgba(30, 30, 34, 230);
                    border-bottom: 2px solid #92E358;
                }
                QTabWidget::pane {
                    border: 1px solid rgba(255, 255, 255, 16);
                    border-radius: 8px;
                    background-color: rgba(255, 255, 255, 5);
                }
                QTabBar::tab { background: transparent; color: #B4B4BC; padding: 6px 14px; margin: 2px; border-radius: 4px; }
                QTabBar::tab:hover { background: rgba(255, 255, 255, 14); color: #F5F5F7; }
                QTabBar::tab:selected { background: rgba(255, 255, 255, 24); color: #FFFFFF; border-bottom: 2px solid #92E358; }
                QScrollBar:vertical { background: transparent; width: 6px; margin: 4px 2px 4px 0px; }
                QScrollBar::handle:vertical { background: rgba(255, 255, 255, 60); border-radius: 3px; min-height: 28px; }
                QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
                QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; height: 0px; }
            )QSS");
        }
        return QString();
    }

    if (style == ModernPlatformStyle::Windows10) {
        if (qtTheme().compare(QStringLiteral("windowsvista"), Qt::CaseInsensitive) == 0) {
            return QString();
        }
        if (windowsDarkMode()) {
            return QStringLiteral(R"QSS(
                QToolTip {
                    background-color: #2B2B2B;
                    color: #FFFFFF;
                    border: 1px solid #484848;
                    border-radius: 0px;
                    padding: 4px 8px;
                }
                QDialog, QWizard { background-color: #1F1F1F; color: #FFFFFF; }
                QMenu {
                    background-color: #2B2B2B;
                    color: #FFFFFF;
                    border: 1px solid #484848;
                    border-radius: 0px;
                    padding: 3px;
                }
                QMenu::item { padding: 6px 24px 6px 12px; border-radius: 0px; }
                QMenu::item:selected { background-color: #404040; }
                QMenu::separator { height: 1px; background: #3D3D3D; margin: 4px 8px; }
                QPushButton {
                    background-color: #333333;
                    border: 1px solid #4A4A4A;
                    border-radius: 0px;
                    padding: 5px 14px;
                    color: #FFFFFF;
                }
                QPushButton:hover { background-color: #424242; border-color: #707070; }
                QPushButton:pressed { background-color: #292929; }
                QPushButton:default {
                    background-color: #92E358;
                    border: 1px solid #92E358;
                    color: #141810;
                    font-weight: 600;
                }
                QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QComboBox {
                    background-color: #171717;
                    border: 1px solid #4A4A4A;
                    border-radius: 0px;
                    padding: 4px 8px;
                    color: #FFFFFF;
                    selection-background-color: #92E358;
                    selection-color: #141810;
                }
                QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus {
                    border: 1px solid #92E358;
                }
                QTabWidget::pane { border: 1px solid #3D3D3D; border-radius: 0px; background-color: #242424; }
                QTabBar::tab { background: transparent; color: #B4B4BC; padding: 6px 14px; margin: 0px 2px; border-radius: 0px; }
                QTabBar::tab:hover { background: #333333; color: #FFFFFF; }
                QTabBar::tab:selected { background: #2D2D2D; color: #FFFFFF; border-bottom: 2px solid #92E358; }
                QScrollBar:vertical { background: #1F1F1F; width: 10px; }
                QScrollBar::handle:vertical { background: #4A4A4A; border-radius: 0px; min-height: 28px; }
                QScrollBar::handle:vertical:hover { background: #686868; }
                QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
                QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; height: 0px; }
            )QSS");
        }
        return QString();
    }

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
