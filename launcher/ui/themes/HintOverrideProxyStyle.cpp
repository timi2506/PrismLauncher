// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2024 TheKodeToad <TheKodeToad@proton.me>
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

#include "HintOverrideProxyStyle.h"

#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>
#include <cmath>

#include "Application.h"
#include "ui/modern/ModernChromeWidgets.h"
#include "ui/themes/ThemeManager.h"

HintOverrideProxyStyle::HintOverrideProxyStyle(QStyle* style) : QProxyStyle(style)
{
    setObjectName(baseStyle()->objectName());
}

int HintOverrideProxyStyle::styleHint(QStyle::StyleHint hint,
                                      const QStyleOption* option,
                                      const QWidget* widget,
                                      QStyleHintReturn* returnData) const
{
    // Prevent instances from being activated on single click
    if (hint == QStyle::SH_ItemView_ActivateItemOnSingleClick)
        return 0;

    // Make clicks on sliders directly set absolute position
    if (hint == QStyle::SH_Slider_AbsoluteSetButtons)
        return Qt::LeftButton | Qt::MiddleButton;
    if (hint == QStyle::SH_Slider_PageSetButtons)
        return Qt::RightButton;

    // Disable popups, they ignore QComboBox#maxVisibleItems
    if (hint == QStyle::SH_ComboBox_Popup)
        return 0;

    return QProxyStyle::styleHint(hint, option, widget, returnData);
}

void HintOverrideProxyStyle::drawPrimitive(QStyle::PrimitiveElement element,
                                           const QStyleOption* option,
                                           QPainter* painter,
                                           const QWidget* widget) const
{
    const QString styleName = baseStyle() ? baseStyle()->objectName() : QString();
    const bool isMacStyle = styleName.compare(QStringLiteral("macos"), Qt::CaseInsensitive) == 0;
    const bool isFusionStyle = styleName.compare(QStringLiteral("fusion"), Qt::CaseInsensitive) == 0;
    const bool isModernTheme = APPLICATION && APPLICATION->themeManager() && APPLICATION->themeManager()->isLiquidGlassActive();
    const bool handleItemCheck =
        (element == QStyle::PE_IndicatorItemViewItemCheck) && (isMacStyle || (isModernTheme && isFusionStyle && isWindowsModernStyle()));
    const bool handleWidgetCheck =
        (element == QStyle::PE_IndicatorCheckBox) && isModernTheme && isFusionStyle && isWindowsModernStyle();

    if (handleItemCheck || handleWidgetCheck) {
        if (!option || !painter) {
            return;
        }

        const qreal side = qBound(12.0, qreal(qMin(option->rect.width(), option->rect.height())) - 2.0, 15.0);
        const QPointF center = QRectF(option->rect).center();
        const QRectF box(std::round(center.x() - side * 0.5) + 0.5, std::round(center.y() - side * 0.5) + 0.5, side - 1.0, side - 1.0);

        const bool enabled = (option->state & QStyle::State_Enabled);
        const bool checked = (option->state & QStyle::State_On);
        const bool partial = (option->state & QStyle::State_NoChange);
        const bool hovered = (option->state & QStyle::State_MouseOver);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        if (!enabled) {
            painter->setOpacity(0.45);
        }

        if (checked || partial) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(option->palette.highlight().color());
            painter->drawRoundedRect(box, 4.0, 4.0);

            QPen markPen(option->palette.highlightedText().color(), 1.85, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter->setPen(markPen);
            painter->setBrush(Qt::NoBrush);
            if (partial) {
                const qreal y = box.center().y();
                painter->drawLine(QPointF(box.left() + side * 0.25, y), QPointF(box.right() - side * 0.25, y));
            } else {
                QPainterPath check;
                check.moveTo(box.left() + side * 0.22, box.top() + side * 0.52);
                check.lineTo(box.left() + side * 0.42, box.top() + side * 0.72);
                check.lineTo(box.left() + side * 0.78, box.top() + side * 0.30);
                painter->drawPath(check);
            }
        } else {
            const bool isDark = option->palette.color(QPalette::Window).lightness() < 128;
            if (isDark) {
                painter->setBrush(QColor(255, 255, 255, hovered ? 28 : 16));
                painter->setPen(QPen(QColor(255, 255, 255, hovered ? 120 : 82), 1.2));
            } else {
                painter->setBrush(QColor(255, 255, 255, 230));
                painter->setPen(QPen(QColor(0, 0, 0, hovered ? 125 : 88), 1.2));
            }
            painter->drawRoundedRect(box, 4.0, 4.0);
        }

        painter->restore();
        return;
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}
