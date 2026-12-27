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

#include "LiquidGlassWidgets.h"
#include "ui/modern/ModernChromeWidgets.h"

#include <QDateTime>
#include <QEnterEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStyle>
#include <QStyleOptionButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>
#include <algorithm>
#include <cmath>
#include <numbers>

#include "BaseInstance.h"
#include "MMCTime.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"

namespace {

void drawHexagon(QPainter& p, const QPointF& c, qreal r)
{
    QPainterPath path;
    for (int i = 0; i < 6; ++i) {
        const qreal angle = (std::numbers::pi / 3.0) * i - std::numbers::pi / 2.0;
        const QPointF pt(c.x() + r * std::cos(angle), c.y() + r * std::sin(angle));
        if (i == 0) {
            path.moveTo(pt);
        } else {
            path.lineTo(pt);
        }
    }
    path.closeSubpath();
    p.drawPath(path);
}

void drawPlatformControlSurface(QPainter& p,
                                const QRectF& rect,
                                ModernPlatformStyle style,
                                const QPalette& pal,
                                bool hovered,
                                bool down,
                                bool enabled)
{
    const bool isDark = isModernDarkPalette(pal);
    const QRectF r = rect.adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal radius = (style == ModernPlatformStyle::Windows10) ? 0.0 : ((style == ModernPlatformStyle::Windows11) ? 4.0 : 8.0);

    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    if (!enabled) {
        p.setOpacity(0.50);
    }

    QColor bg;
    if (style == ModernPlatformStyle::Windows11) {
        if (down) {
            bg = isDark ? QColor(255, 255, 255, 10) : QColor(0, 0, 0, 12);
        } else if (hovered && enabled) {
            bg = isDark ? QColor(255, 255, 255, 24) : QColor(255, 255, 255, 235);
        } else {
            bg = isDark ? QColor(255, 255, 255, 15) : QColor(255, 255, 255, 200);
        }
        QLinearGradient borderGrad(r.topLeft(), r.bottomLeft());
        if (isDark) {
            borderGrad.setColorAt(0.0, QColor(255, 255, 255, hovered ? 48 : 28));
            borderGrad.setColorAt(1.0, QColor(255, 255, 255, hovered ? 24 : 14));
        } else {
            borderGrad.setColorAt(0.0, QColor(0, 0, 0, hovered ? 36 : 18));
            borderGrad.setColorAt(1.0, QColor(0, 0, 0, hovered ? 60 : 42));
        }
        p.setPen(QPen(borderGrad, 1.0));
        p.setBrush(bg);
        p.drawRoundedRect(r, radius, radius);
    } else if (style == ModernPlatformStyle::Windows10) {
        if (down) {
            bg = isDark ? QColor(255, 255, 255, 12) : QColor(0, 0, 0, 18);
        } else if (hovered && enabled) {
            bg = isDark ? QColor(255, 255, 255, 26) : QColor(0, 0, 0, 10);
        } else {
            bg = isDark ? QColor(255, 255, 255, 16) : QColor(255, 255, 255, 220);
        }
        p.setPen(QPen(isDark ? QColor(255, 255, 255, hovered ? 75 : 34) : QColor(0, 0, 0, hovered ? 75 : 38), 1.0));
        p.setBrush(bg);
        p.drawRect(r);
    } else {
        if (down) {
            bg = isDark ? QColor(255, 255, 255, 36) : QColor(0, 0, 0, 26);
        } else if (hovered && enabled) {
            bg = isDark ? QColor(255, 255, 255, 28) : QColor(0, 0, 0, 20);
        } else {
            bg = isDark ? QColor(255, 255, 255, 18) : QColor(0, 0, 0, 12);
        }
        p.setPen(QPen(isDark ? QColor(255, 255, 255, 22) : QColor(0, 0, 0, 24), 1.0));
        p.setBrush(bg);
        p.drawRoundedRect(r, radius, radius);
    }
    p.restore();
}

void drawGlyph(QPainter& p, LiquidGlassGlyph glyph, const QRectF& r, const QColor& color)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);

    QPen pen(color, 1.65, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    const QPointF c = r.center();
    const qreal s = std::min(r.width(), r.height());

    switch (glyph) {
        case LiquidGlassGlyph::News: {
            const qreal w = s * 0.52;
            const qreal h = s * 0.44;
            QRectF paper(c.x() - w * 0.5, c.y() - h * 0.5, w, h);
            p.drawRoundedRect(paper, 2.2, 2.2);
            QRectF thumb(paper.left() + 3.0, paper.top() + 3.2, w * 0.34, h * 0.36);
            p.drawRect(thumb);
            p.drawLine(QPointF(thumb.right() + 2.5, thumb.top() + 1.2), QPointF(paper.right() - 2.5, thumb.top() + 1.2));
            p.drawLine(QPointF(thumb.right() + 2.5, thumb.bottom() - 0.5), QPointF(paper.right() - 2.5, thumb.bottom() - 0.5));
            p.drawLine(QPointF(paper.left() + 3.0, paper.bottom() - 3.2), QPointF(paper.right() - 2.5, paper.bottom() - 3.2));
            break;
        }
        case LiquidGlassGlyph::Help: {
            p.drawEllipse(c, s * 0.28, s * 0.28);
            QFont f = p.font();
            f.setPointSizeF(s * 0.34);
            f.setWeight(QFont::DemiBold);
            p.setFont(f);
            p.drawText(r, Qt::AlignCenter, QStringLiteral("?"));
            break;
        }
        case LiquidGlassGlyph::Folder: {
            const qreal w = s * 0.54;
            const qreal h = s * 0.40;
            const qreal left = c.x() - w * 0.5;
            const qreal top = c.y() - h * 0.5;
            QPainterPath path;
            path.moveTo(left + 2.0, top);
            path.lineTo(left + w * 0.36, top);
            path.lineTo(left + w * 0.46, top + h * 0.18);
            path.lineTo(left + w - 2.0, top + h * 0.18);
            path.quadTo(left + w, top + h * 0.18, left + w, top + h * 0.18 + 2.0);
            path.lineTo(left + w, top + h - 2.0);
            path.quadTo(left + w, top + h, left + w - 2.0, top + h);
            path.lineTo(left + 2.0, top + h);
            path.quadTo(left, top + h, left, top + h - 2.0);
            path.lineTo(left, top + 2.0);
            path.quadTo(left, top, left + 2.0, top);
            p.drawPath(path);
            break;
        }
        case LiquidGlassGlyph::Settings: {
            const qreal w = s * 0.52;
            const qreal left = c.x() - w * 0.5;
            const qreal right = c.x() + w * 0.5;
            const qreal ys[3] = { c.y() - 4.5, c.y(), c.y() + 4.5 };
            const qreal xs[3] = { left + w * 0.30, left + w * 0.68, left + w * 0.42 };
            for (int i = 0; i < 3; ++i) {
                p.drawLine(QPointF(left, ys[i]), QPointF(right, ys[i]));
                p.setBrush(color);
                p.drawEllipse(QPointF(xs[i], ys[i]), 2.0, 2.0);
                p.setBrush(Qt::NoBrush);
            }
            break;
        }
        case LiquidGlassGlyph::Update: {
            QPainterPath cloud;
            cloud.moveTo(c.x() - 6.0, c.y() + 3.0);
            cloud.cubicTo(c.x() - 9.5, c.y() + 3.0, c.x() - 9.5, c.y() - 2.5, c.x() - 5.5, c.y() - 3.0);
            cloud.cubicTo(c.x() - 4.5, c.y() - 7.5, c.x() + 2.5, c.y() - 7.5, c.x() + 4.0, c.y() - 3.0);
            cloud.cubicTo(c.x() + 8.5, c.y() - 2.8, c.x() + 8.5, c.y() + 3.0, c.x() + 5.0, c.y() + 3.0);
            p.drawPath(cloud);
            p.drawLine(QPointF(c.x(), c.y() - 1.5), QPointF(c.x(), c.y() + 6.5));
            p.drawLine(QPointF(c.x() - 2.8, c.y() + 4.0), QPointF(c.x(), c.y() + 6.8));
            p.drawLine(QPointF(c.x() + 2.8, c.y() + 4.0), QPointF(c.x(), c.y() + 6.8));
            break;
        }
        case LiquidGlassGlyph::Cat: {
            QPainterPath cat;
            cat.moveTo(c.x() - 6.5, c.y() + 6.0);
            cat.lineTo(c.x() - 6.5, c.y() - 2.0);
            cat.lineTo(c.x() - 7.5, c.y() - 7.0);
            cat.lineTo(c.x() - 3.2, c.y() - 4.2);
            cat.lineTo(c.x() + 1.2, c.y() - 4.2);
            cat.lineTo(c.x() + 5.2, c.y() - 7.0);
            cat.lineTo(c.x() + 4.5, c.y() - 1.5);
            cat.cubicTo(c.x() + 5.0, c.y() + 2.5, c.x() + 4.0, c.y() + 6.0, c.x() + 1.0, c.y() + 6.0);
            p.drawPath(cat);
            // tail
            QPainterPath tail;
            tail.moveTo(c.x() + 3.5, c.y() + 5.0);
            tail.cubicTo(c.x() + 8.5, c.y() + 5.0, c.x() + 8.5, c.y() + 0.5, c.x() + 6.5, c.y() + 0.5);
            p.drawPath(tail);
            break;
        }
        case LiquidGlassGlyph::AddHex: {
            drawHexagon(p, c, s * 0.30);
            const qreal arm = s * 0.14;
            p.drawLine(QPointF(c.x() - arm, c.y()), QPointF(c.x() + arm, c.y()));
            p.drawLine(QPointF(c.x(), c.y() - arm), QPointF(c.x(), c.y() + arm));
            break;
        }
        case LiquidGlassGlyph::MoreDots: {
            p.setPen(Qt::NoPen);
            p.setBrush(color);
            for (int dx : { -5, 0, 5 }) {
                p.drawEllipse(QPointF(c.x() + dx, c.y()), 1.65, 1.65);
            }
            break;
        }
        case LiquidGlassGlyph::Play: {
            p.setPen(Qt::NoPen);
            p.setBrush(color);
            const qreal pr = s * 0.24;
            const QPointF offset(pr * 0.15, 0);
            QPainterPath tri;
            tri.moveTo(c.x() - pr * 0.72 + offset.x(), c.y() - pr);
            tri.lineTo(c.x() + pr + offset.x(), c.y());
            tri.lineTo(c.x() - pr * 0.72 + offset.x(), c.y() + pr);
            tri.closeSubpath();
            p.drawPath(tri);
            break;
        }
        case LiquidGlassGlyph::Stop: {
            p.setPen(Qt::NoPen);
            p.setBrush(color);
            const qreal side = s * 0.34;
            p.drawRoundedRect(QRectF(c.x() - side * 0.5, c.y() - side * 0.5, side, side), 3.0, 3.0);
            break;
        }
        case LiquidGlassGlyph::KillHex: {
            drawHexagon(p, c, s * 0.29);
            const qreal arm = s * 0.11;
            p.drawLine(QPointF(c.x() - arm, c.y() - arm), QPointF(c.x() + arm, c.y() + arm));
            p.drawLine(QPointF(c.x() + arm, c.y() - arm), QPointF(c.x() - arm, c.y() + arm));
            break;
        }
        case LiquidGlassGlyph::EditHex: {
            drawHexagon(p, c, s * 0.33);
            const qreal w = s * 0.24;
            p.drawLine(QPointF(c.x() - w * 0.5, c.y() - 2.2), QPointF(c.x() + w * 0.5, c.y() - 2.2));
            p.drawLine(QPointF(c.x() - w * 0.5, c.y() + 2.2), QPointF(c.x() + w * 0.5, c.y() + 2.2));
            p.setBrush(color);
            p.drawEllipse(QPointF(c.x() - 1.5, c.y() - 2.2), 1.3, 1.3);
            p.drawEllipse(QPointF(c.x() + 1.5, c.y() + 2.2), 1.3, 1.3);
            break;
        }
        case LiquidGlassGlyph::Export: {
            const qreal w = s * 0.44;
            const qreal h = s * 0.32;
            QRectF box(c.x() - w * 0.5, c.y() - h * 0.15, w, h);
            QPainterPath tray;
            tray.moveTo(box.left() + 2.5, box.top());
            tray.lineTo(box.left(), box.top());
            tray.lineTo(box.left(), box.bottom());
            tray.lineTo(box.right(), box.bottom());
            tray.lineTo(box.right(), box.top());
            tray.lineTo(box.right() - 2.5, box.top());
            p.drawPath(tray);
            p.drawLine(QPointF(c.x(), box.center().y()), QPointF(c.x(), c.y() - s * 0.32));
            p.drawLine(QPointF(c.x() - 3.2, c.y() - s * 0.20), QPointF(c.x(), c.y() - s * 0.32));
            p.drawLine(QPointF(c.x() + 3.2, c.y() - s * 0.20), QPointF(c.x(), c.y() - s * 0.32));
            break;
        }
        case LiquidGlassGlyph::DuplicateHex: {
            drawHexagon(p, QPointF(c.x() - 2.5, c.y() + 1.5), s * 0.24);
            drawHexagon(p, QPointF(c.x() + 2.5, c.y() - 1.5), s * 0.24);
            break;
        }
        case LiquidGlassGlyph::Shortcut: {
            QPainterPath arrow;
            arrow.moveTo(c.x() - 5.5, c.y() + 5.5);
            arrow.cubicTo(c.x() - 5.5, c.y() - 1.5, c.x() - 1.0, c.y() - 3.0, c.x() + 5.5, c.y() - 3.0);
            p.drawPath(arrow);
            p.drawLine(QPointF(c.x() + 2.0, c.y() - 6.2), QPointF(c.x() + 5.8, c.y() - 3.0));
            p.drawLine(QPointF(c.x() + 2.0, c.y() + 0.2), QPointF(c.x() + 5.8, c.y() - 3.0));
            break;
        }
        case LiquidGlassGlyph::DeleteTrash: {
            const qreal w = s * 0.38;
            const qreal h = s * 0.42;
            const qreal top = c.y() - h * 0.38;
            p.drawLine(QPointF(c.x() - w * 0.65, top), QPointF(c.x() + w * 0.65, top));
            p.drawRoundedRect(QRectF(c.x() - w * 0.24, top - 3.2, w * 0.48, 3.2), 1.0, 1.0);
            p.drawRoundedRect(QRectF(c.x() - w * 0.45, top, w * 0.90, h * 0.90), 2.0, 2.0);
            p.drawLine(QPointF(c.x() - 2.2, top + 3.2), QPointF(c.x() - 2.2, top + h * 0.72));
            p.drawLine(QPointF(c.x() + 2.2, top + 3.2), QPointF(c.x() + 2.2, top + h * 0.72));
            break;
        }
    }

    p.restore();
}

QPixmap buildMinecraftBust(const QByteArray& skinBytes, const QPixmap& fallbackFace, int targetSize)
{
    QPixmap skin;
    if (!skinBytes.isEmpty() && skin.loadFromData(skinBytes, "PNG")) {
        QPixmap canvas(16, 16);
        canvas.fill(Qt::transparent);
        QPainter p(&canvas);
        // Head (8x8 at center top)
        p.drawPixmap(4, 0, skin.copy(8, 8, 8, 8));
        p.drawPixmap(4, 0, skin.copy(40, 8, 8, 8));
        // Torso (8x8 below head)
        p.drawPixmap(4, 8, skin.copy(20, 20, 8, 8));
        // Arms (4x8 on each side)
        p.drawPixmap(0, 8, skin.copy(44, 20, 4, 8));
        p.drawPixmap(12, 8, skin.copy(44, 20, 4, 8));
        // Optional jacket/sleeve overlays for 64x64 skins
        if (skin.height() >= 64) {
            p.drawPixmap(4, 8, skin.copy(20, 36, 8, 8));
            p.drawPixmap(0, 8, skin.copy(44, 36, 4, 8));
            p.drawPixmap(12, 8, skin.copy(52, 52, 4, 8));
        }
        p.end();
        return canvas.scaled(targetSize, targetSize, Qt::KeepAspectRatio, Qt::FastTransformation);
    }

    if (!fallbackFace.isNull()) {
        return fallbackFace.scaled(targetSize, targetSize, Qt::KeepAspectRatio, Qt::FastTransformation);
    }

    QPixmap placeholder(targetSize, targetSize);
    placeholder.fill(Qt::transparent);
    QPainter p(&placeholder);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setBrush(QColor(255, 255, 255, 30));
    p.setPen(QPen(QColor(255, 255, 255, 60), 1.5));
    p.drawRoundedRect(QRectF(4, 4, targetSize - 8, targetSize - 8), 14, 14);
    p.end();
    return placeholder;
}

}  // namespace

LiquidGlassIconButton::LiquidGlassIconButton(LiquidGlassGlyph glyph, ButtonStyle style, QWidget* parent)
    : QAbstractButton(parent), m_glyph(glyph), m_style(style)
{
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setFocusPolicy(Qt::NoFocus);

    if (m_style == ButtonStyle::GridAction) {
        m_glyphColor = QColor(146, 227, 88);
    } else if (m_style == ButtonStyle::AccentCircle) {
        m_glyphColor = QColor(20, 24, 16);
    }
}

void LiquidGlassIconButton::setGlyph(LiquidGlassGlyph glyph)
{
    if (m_glyph != glyph) {
        m_glyph = glyph;
        update();
    }
}

void LiquidGlassIconButton::setAccentColor(const QColor& color)
{
    m_accentColor = color;
    update();
}

void LiquidGlassIconButton::setGlyphColor(const QColor& color)
{
    m_glyphColor = color;
    update();
}

void LiquidGlassIconButton::setMenu(QMenu* menu)
{
    m_menu = menu;
}

QSize LiquidGlassIconButton::sizeHint() const
{
    switch (m_style) {
        case ButtonStyle::GlassCircle:
        case ButtonStyle::AccentCircle:
            return QSize(34, 34);
        case ButtonStyle::GlassDropdown:
            return QSize(54, 34);
        case ButtonStyle::GlassSegment:
            return QSize(32, 34);
        case ButtonStyle::GridAction:
            return QSize(68, 56);
    }
    return QSize(34, 34);
}

QSize LiquidGlassIconButton::minimumSizeHint() const
{
    return sizeHint();
}

void LiquidGlassIconButton::mousePressEvent(QMouseEvent* event)
{
    if (m_menu && event->button() == Qt::LeftButton) {
        const QPoint popupPos = mapToGlobal(QPoint(0, height() + 6));
        m_menu->popup(popupPos);
        event->accept();
        return;
    }
    QAbstractButton::mousePressEvent(event);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void LiquidGlassIconButton::enterEvent(QEnterEvent* event)
#else
void LiquidGlassIconButton::enterEvent(QEvent* event)
#endif
{
    m_hovered = true;
    update();
    QAbstractButton::enterEvent(event);
}

void LiquidGlassIconButton::leaveEvent(QEvent* event)
{
    m_hovered = false;
    update();
    QAbstractButton::leaveEvent(event);
}

void LiquidGlassIconButton::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r(rect());

    if (m_style == ButtonStyle::AccentCircle) {
        if (activeModernPlatformStyle() != ModernPlatformStyle::MacOS) {
            const bool isWin11 = (activeModernPlatformStyle() == ModernPlatformStyle::Windows11);
            const bool isWin10 = (activeModernPlatformStyle() == ModernPlatformStyle::Windows10);
            const QRectF fillRect = r.adjusted(1.0, 1.0, -1.0, -1.0);
            const qreal radius = isWin11 ? 4.0 : (isWin10 ? 0.0 : fillRect.height() * 0.5);
            QColor fill = m_accentColor;
            if (!isEnabled()) {
                fill.setAlpha(110);
            } else if (isDown()) {
                fill = fill.darker(112);
            } else if (m_hovered) {
                fill = fill.lighter(108);
            }
            p.setPen(QPen(QColor(255, 255, 255, 70), 1.0));
            p.setBrush(fill);
            p.drawRoundedRect(fillRect, radius, radius);
        } else if (isEnabled() && (isDown() || m_hovered)) {
            p.setPen(Qt::NoPen);
            p.setBrush(isDown() ? QColor(0, 0, 0, 28) : QColor(255, 255, 255, 34));
            p.drawEllipse(r.adjusted(1.5, 1.5, -1.5, -1.5));
        }

        QColor glyphCol = m_glyphColor;
        if (!isEnabled()) {
            glyphCol.setAlpha(130);
        }
        drawGlyph(p, m_glyph, r, glyphCol);
        return;
    }

    if (m_style == ButtonStyle::GridAction) {
        const ModernPlatformStyle style = activeModernPlatformStyle();
        const bool isDark = (style == ModernPlatformStyle::MacOS) || isModernDarkPalette(palette());
        if (m_hovered && isEnabled()) {
            if (style == ModernPlatformStyle::MacOS) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(255, 255, 255, 22));
                p.drawRoundedRect(r.adjusted(2, 1, -2, -1), 10.0, 10.0);
            } else if (style == ModernPlatformStyle::Windows10) {
                p.setPen(QPen(isDark ? QColor(255, 255, 255, 68) : QColor(0, 0, 0, 58), 1.0));
                p.setBrush(isDark ? QColor(255, 255, 255, 18) : QColor(0, 0, 0, 12));
                p.drawRect(r.adjusted(2, 1, -2, -1));
            } else {
                const qreal rad = (style == ModernPlatformStyle::Windows11) ? 4.0 : 6.0;
                p.setPen(Qt::NoPen);
                p.setBrush(isDark ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 14));
                p.drawRoundedRect(r.adjusted(2, 1, -2, -1), rad, rad);
            }
        }
        QColor iconCol = m_glyphColor;
        QColor textCol = (style == ModernPlatformStyle::MacOS) ? QColor(174, 174, 178) : palette().color(QPalette::WindowText);
        if (style != ModernPlatformStyle::MacOS) {
            textCol.setAlpha(190);
            if (!isDark) {
                if (iconCol == QColor(146, 227, 88)) {
                    iconCol = QColor(52, 132, 22);
                } else if (iconCol == QColor(255, 91, 91)) {
                    iconCol = QColor(196, 43, 43);
                }
            }
        }
        if (!isEnabled()) {
            iconCol.setAlpha(style == ModernPlatformStyle::MacOS ? 85 : 125);
            textCol.setAlpha(style == ModernPlatformStyle::MacOS ? 95 : 130);
        } else if (style != ModernPlatformStyle::MacOS) {
            textCol.setAlpha(215);
        }
        const QRectF iconRect(r.left(), r.top() + 2.0, r.width(), 28.0);
        drawGlyph(p, m_glyph, iconRect, iconCol);

        QFont f = font();
        f.setPointSizeF(style == ModernPlatformStyle::MacOS ? 10.5 : 9.0);
        p.setFont(f);
        p.setPen(textCol);
        const QRectF textRect(r.left(), r.top() + 29.0, r.width(), r.height() - 30.0);
        p.drawText(textRect, Qt::AlignTop | Qt::AlignHCenter | Qt::TextWordWrap, text());
        return;
    }

    if (activeModernPlatformStyle() != ModernPlatformStyle::MacOS) {
        const ModernPlatformStyle style = activeModernPlatformStyle();
        drawPlatformControlSurface(p, r, style, palette(), m_hovered, isDown(), isEnabled());

        QColor iconCol = palette().color(QPalette::WindowText);
        if (!isEnabled()) {
            iconCol.setAlpha(110);
        }
        drawGlyph(p, m_glyph, r, iconCol);
        return;
    }

    // Native NSGlassEffectView sits beneath GlassCircle / GlassDropdown / GlassSegment.
    // Draw only subtle hover/checked/disabled state highlights.
    if (m_hovered || isDown() || (isCheckable() && isChecked())) {
        p.setPen(Qt::NoPen);
        if (isCheckable() && isChecked()) {
            p.setBrush(QColor(146, 227, 88, 60));
        } else if (isDown()) {
            p.setBrush(QColor(255, 255, 255, 36));
        } else {
            p.setBrush(QColor(255, 255, 255, 20));
        }
        const qreal rad = (m_style == ButtonStyle::GlassSegment) ? 14.0 : std::min(r.width(), r.height()) * 0.5;
        p.drawRoundedRect(r.adjusted(1.5, 1.5, -1.5, -1.5), rad, rad);
    }

    QColor iconCol = (isCheckable() && isChecked()) ? QColor(146, 227, 88) : m_glyphColor;
    if (!isEnabled()) {
        iconCol.setAlpha(85);
    }

    if (m_style == ButtonStyle::GlassDropdown) {
        const QRectF iconArea(r.left() + 4.0, r.top(), r.width() - 18.0, r.height());
        drawGlyph(p, m_glyph, iconArea, iconCol);

        // Small chevron down
        p.setPen(QPen(iconCol, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const QPointF ch(r.right() - 12.0, r.center().y() + 0.5);
        p.drawLine(QPointF(ch.x() - 3.2, ch.y() - 1.5), QPointF(ch.x(), ch.y() + 1.8));
        p.drawLine(QPointF(ch.x(), ch.y() + 1.8), QPointF(ch.x() + 3.2, ch.y() - 1.5));
    } else {
        drawGlyph(p, m_glyph, r, iconCol);
    }
}

// ============================================================================
// LiquidGlassTopBar
// ============================================================================

LiquidGlassTopBar::LiquidGlassTopBar(QWidget* parent) : QWidget(parent)
{
    setFixedHeight(44);
    setAttribute(Qt::WA_TranslucentBackground);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(78, 5, 14, 5);
    layout->setSpacing(10);

    m_newsBtn = new LiquidGlassIconButton(LiquidGlassGlyph::News, LiquidGlassIconButton::ButtonStyle::GlassCircle, this);
    m_newsBtn->setFixedSize(34, 34);
    layout->addWidget(m_newsBtn);

    layout->addStretch(1);

    m_helpBtn = new LiquidGlassIconButton(LiquidGlassGlyph::Help, LiquidGlassIconButton::ButtonStyle::GlassDropdown, this);
    m_helpBtn->setFixedSize(54, 34);
    layout->addWidget(m_helpBtn);

    m_foldersBtn = new LiquidGlassIconButton(LiquidGlassGlyph::Folder, LiquidGlassIconButton::ButtonStyle::GlassDropdown, this);
    m_foldersBtn->setFixedSize(54, 34);
    layout->addWidget(m_foldersBtn);

    m_utilityCapsule = new QWidget(this);
    m_utilityCapsule->setAttribute(Qt::WA_TranslucentBackground);
    m_utilityLayout = new QHBoxLayout(m_utilityCapsule);
    m_utilityLayout->setContentsMargins(4, 0, 4, 0);
    m_utilityLayout->setSpacing(2);

    m_settingsBtn = new LiquidGlassIconButton(LiquidGlassGlyph::Settings, LiquidGlassIconButton::ButtonStyle::GlassSegment, m_utilityCapsule);
    m_settingsBtn->setFixedSize(30, 34);
    m_settingsBtn->setToolTip(tr("Settings"));
    m_utilityLayout->addWidget(m_settingsBtn);

    m_updateBtn = new LiquidGlassIconButton(LiquidGlassGlyph::Update, LiquidGlassIconButton::ButtonStyle::GlassSegment, m_utilityCapsule);
    m_updateBtn->setFixedSize(30, 34);
    m_updateBtn->setToolTip(tr("Check for updates"));
    m_utilityLayout->addWidget(m_updateBtn);

    m_catBtn = new LiquidGlassIconButton(LiquidGlassGlyph::Cat, LiquidGlassIconButton::ButtonStyle::GlassSegment, m_utilityCapsule);
    m_catBtn->setFixedSize(30, 34);
    m_catBtn->setCheckable(true);
    m_catBtn->setToolTip(tr("Toggle cat"));
    m_utilityLayout->addWidget(m_catBtn);

    layout->addWidget(m_utilityCapsule);

    m_addBtn = new LiquidGlassIconButton(LiquidGlassGlyph::AddHex, LiquidGlassIconButton::ButtonStyle::AccentCircle, this);
    m_addBtn->setFixedSize(34, 34);
    m_addBtn->setToolTip(tr("Add Instance"));
    layout->addWidget(m_addBtn);

    updateUtilityCapsuleLayout();
}

void LiquidGlassTopBar::setUpdateVisible(bool visible)
{
    m_updateBtn->setVisible(visible);
    updateUtilityCapsuleLayout();
}

void LiquidGlassTopBar::setCatVisible(bool visible)
{
    m_catBtn->setVisible(visible);
    updateUtilityCapsuleLayout();
}

void LiquidGlassTopBar::setCatChecked(bool checked)
{
    m_catBtn->setChecked(checked);
}

void LiquidGlassTopBar::setNewsTooltip(const QString& text)
{
    m_newsBtn->setToolTip(text);
}

void LiquidGlassTopBar::updateUtilityCapsuleLayout()
{
    m_utilityCapsule->adjustSize();
    updateGeometry();
}

void LiquidGlassTopBar::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && window() && window()->windowHandle()) {
        window()->windowHandle()->startSystemMove();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void LiquidGlassTopBar::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && window()) {
        if (window()->isMaximized()) {
            window()->showNormal();
        } else {
            window()->showMaximized();
        }
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

// ============================================================================
// LiquidGlassAccountWidget
// ============================================================================

LiquidGlassAccountWidget::LiquidGlassAccountWidget(QWidget* parent) : QWidget(parent)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setCursor(Qt::PointingHandCursor);
    setMouseTracking(true);
    m_displayName = tr("Accounts");
    m_avatar = buildMinecraftBust({}, {}, 64);
    setFixedSize(sizeHint());
}

void LiquidGlassAccountWidget::setAccount(const QString& displayName, const QPixmap& avatar)
{
    m_displayName = displayName.isEmpty() ? tr("Accounts") : displayName;
    m_avatar = avatar.isNull() ? buildMinecraftBust({}, {}, 64) : avatar;
    setFixedSize(sizeHint());
    update();
}

void LiquidGlassAccountWidget::setMenu(QMenu* menu)
{
    m_menu = menu;
}

QRect LiquidGlassAccountWidget::pillRectLocal() const
{
    const int pillH = 28;
    return QRect(0, height() - pillH, width(), pillH);
}

QSize LiquidGlassAccountWidget::sizeHint() const
{
    QFont f = font();
    f.setPointSizeF(12.5);
    f.setWeight(QFont::Medium);
    QFontMetrics fm(f);
    const int textW = fm.horizontalAdvance(m_displayName);
    const int w = std::max(88, textW + 42);
    return QSize(w, 78);
}

#ifdef Q_OS_MACOS
MacLiquidGlass::NativeButtonSpec LiquidGlassAccountWidget::nativeButtonSpec(QWidget* rootWindow) const
{
    MacLiquidGlass::NativeButtonSpec spec;
    spec.id = QStringLiteral("account_pill");
    spec.kind = MacLiquidGlass::NativeButtonKind::GlassCapsule;
    spec.title = m_displayName;
    spec.symbolName = QStringLiteral("chevron.right");
    spec.popupMenu = m_menu;
    spec.popupMenuAbove = true;
    spec.visible = (rootWindow && isVisible());
    if (spec.visible) {
        const QRect r = pillRectLocal();
        spec.rect = QRect(mapTo(rootWindow, r.topLeft()), r.size());
    }
    return spec;
}
#endif

void LiquidGlassAccountWidget::mousePressEvent(QMouseEvent* event)
{
    if (m_menu && event->button() == Qt::LeftButton) {
        const QSize menuHint = m_menu->sizeHint();
        const QPoint topLeft = mapToGlobal(QPoint(0, -menuHint.height() - 6));
        m_menu->popup(topLeft);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void LiquidGlassAccountWidget::enterEvent(QEnterEvent* event)
{
    m_hovered = true;
    update();
    QWidget::enterEvent(event);
}
#else
void LiquidGlassAccountWidget::enterEvent(QEvent* event)
{
    m_hovered = true;
    update();
    QWidget::enterEvent(event);
}
#endif

void LiquidGlassAccountWidget::leaveEvent(QEvent* event)
{
    m_hovered = false;
    update();
    QWidget::leaveEvent(event);
}

void LiquidGlassAccountWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const ModernPlatformStyle style = activeModernPlatformStyle();
    if (style != ModernPlatformStyle::MacOS) {
        const QRect pill = pillRectLocal();
        drawPlatformControlSurface(p, QRectF(pill), style, palette(), m_hovered, false, isEnabled());

        const QColor fg = palette().color(QPalette::WindowText);
        QFont f = font();
        f.setPointSizeF(10.0);
        f.setWeight(QFont::Medium);
        p.setFont(f);
        p.setPen(fg);
        const QRectF textRect = QRectF(pill).adjusted(12, 0, -22, 0);
        const QString elided = p.fontMetrics().elidedText(m_displayName, Qt::ElideRight, int(textRect.width()));
        p.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, elided);

        // Small right chevron
        QColor chevCol = fg;
        chevCol.setAlpha(185);
        p.setPen(QPen(chevCol, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const qreal cx = pill.right() - 12.0;
        const qreal cy = pill.center().y();
        p.drawLine(QPointF(cx - 2.5, cy - 3.5), QPointF(cx + 1.5, cy));
        p.drawLine(QPointF(cx + 1.5, cy), QPointF(cx - 2.5, cy + 3.5));
    }

    // Draw Minecraft bust slightly behind/above the top of the pill
    if (!m_avatar.isNull()) {
        const int avatarSize = 54;
        const int ax = (width() - avatarSize) / 2;
        const int ay = 0;
        p.drawPixmap(QRect(ax, ay, avatarSize, avatarSize), m_avatar);
    }
}

// ============================================================================
// LiquidGlassInspectorPanel
// ============================================================================

namespace {
class RoundedIconButton : public QAbstractButton {
   public:
    explicit RoundedIconButton(QWidget* parent = nullptr) : QAbstractButton(parent)
    {
        setFixedSize(96, 96);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_TranslucentBackground);
        setFocusPolicy(Qt::NoFocus);
    }

    void setDisplayIcon(const QIcon& icon)
    {
        m_icon = icon;
        update();
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);

        const QRectF r(rect());
        if (underMouse() && isEnabled()) {
            p.setPen(QPen(QColor(255, 255, 255, 65), 1.5));
            p.setBrush(QColor(255, 255, 255, 16));
            p.drawRoundedRect(r.adjusted(1, 1, -1, -1), 19.0, 19.0);
        }

        if (!m_icon.isNull()) {
            const QRect iconRect = rect().adjusted(4, 4, -4, -4);
            QPainterPath clip;
            clip.addRoundedRect(QRectF(iconRect), 16.0, 16.0);
            p.setClipPath(clip);
            m_icon.paint(&p, iconRect, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled);
        }
    }

   private:
    QIcon m_icon;
};

class HexagonLaunchButton : public QAbstractButton {
   public:
    explicit HexagonLaunchButton(QWidget* parent = nullptr) : QAbstractButton(parent)
    {
        setFixedSize(68, 72);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_TranslucentBackground);
        setFocusPolicy(Qt::NoFocus);
        setMouseTracking(true);
    }

    void setRunning(bool running)
    {
        m_running = running;
        setToolTip(running ? tr("Kill") : tr("Launch"));
        update();
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        if (!isEnabled()) {
            p.setOpacity(0.42);
        }

        const ModernPlatformStyle platform = activeModernPlatformStyle();
        const bool isDark = (platform == ModernPlatformStyle::MacOS) || isModernDarkPalette(palette());

        const QRectF r(rect());
        const qreal cx = r.center().x();
        const qreal cy = r.center().y();
        const qreal rx = std::max(1.0, r.width() * 0.5 - 2.5);
        const qreal ry = std::max(1.0, r.height() * 0.5 - 2.5);
        const qreal baseRad = std::min(rx / 0.8660254, ry);
        const qreal rad = (platform == ModernPlatformStyle::Windows10 && isDown()) ? baseRad * 0.96 : baseRad;

        QPointF pts[6];
        for (int i = 0; i < 6; ++i) {
            const qreal angle = (std::numbers::pi / 3.0) * i - (std::numbers::pi / 2.0);
            pts[i] = QPointF(cx + rad * std::cos(angle), cy + rad * std::sin(angle));
        }

        const qreal cornerOffset = (platform == ModernPlatformStyle::Windows10)
                                       ? 2.5
                                       : ((platform == ModernPlatformStyle::Windows11) ? 7.0 : 7.5);
        auto unitVec = [](const QPointF& a, const QPointF& b) {
            const qreal dx = b.x() - a.x();
            const qreal dy = b.y() - a.y();
            const qreal len = std::hypot(dx, dy);
            return len > 0.0001 ? QPointF(dx / len, dy / len) : QPointF(0, 0);
        };

        QPainterPath hex;
        for (int i = 0; i < 6; ++i) {
            const QPointF& prev = pts[(i + 5) % 6];
            const QPointF& curr = pts[i];
            const QPointF& next = pts[(i + 1) % 6];
            const QPointF pIn = curr + unitVec(curr, prev) * cornerOffset;
            const QPointF pOut = curr + unitVec(curr, next) * cornerOffset;
            if (i == 0) {
                hex.moveTo(pIn);
            } else {
                hex.lineTo(pIn);
            }
            hex.quadTo(curr, pOut);
        }
        hex.closeSubpath();

        QColor baseCol;
        if (m_running) {
            baseCol = (platform == ModernPlatformStyle::LinuxNative) ? QColor(224, 27, 36) : QColor(232, 72, 85);
        } else {
            baseCol = isDark ? QColor(146, 227, 88) : QColor(63, 140, 24);
        }
        if (isDown()) {
            baseCol = baseCol.darker(114);
        } else if (m_hovered && isEnabled()) {
            baseCol = baseCol.lighter(isDark ? 108 : 112);
        }

        if (platform == ModernPlatformStyle::Windows11) {
            // Subtle Fluent elevation drop shadow
            p.save();
            p.translate(0, 1.5);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0, 0, 0, isDark ? 65 : 35));
            p.drawPath(hex);
            p.restore();

            QLinearGradient borderGrad(0, cy - rad, 0, cy + rad);
            borderGrad.setColorAt(0.0, QColor(255, 255, 255, 72));
            borderGrad.setColorAt(1.0, QColor(0, 0, 0, 68));
            p.setPen(QPen(borderGrad, 1.0));
            p.setBrush(baseCol);
            p.drawPath(hex);
        } else if (platform == ModernPlatformStyle::Windows10) {
            // Crisp UWP matte hexagon + Reveal border on hover
            if (m_hovered && isEnabled()) {
                p.setPen(QPen(isDark ? QColor(255, 255, 255, 175) : QColor(0, 0, 0, 150), 2.0));
            } else {
                p.setPen(QPen(baseCol.darker(118), 1.0));
            }
            p.setBrush(baseCol);
            p.drawPath(hex);
        } else {
            // Linux native (Adwaita/Breeze) or macOS fallback
            p.setPen(QPen(isDark ? QColor(255, 255, 255, 38) : QColor(0, 0, 0, 44), 1.0));
            p.setBrush(baseCol);
            p.drawPath(hex);

            QLinearGradient sheen(0, cy - rad, 0, cy + rad);
            sheen.setColorAt(0.0, QColor(255, 255, 255, isDark ? 36 : 24));
            sheen.setColorAt(0.45, QColor(255, 255, 255, 0));
            p.setPen(Qt::NoPen);
            p.setBrush(sheen);
            p.drawPath(hex);
        }

        const QColor glyphCol = (m_running || !isDark) ? QColor(255, 255, 255) : QColor(20, 24, 16);
        p.setBrush(glyphCol);
        p.setPen(Qt::NoPen);
        if (m_running) {
            p.drawRoundedRect(QRectF(cx - 8.5, cy - 8.5, 17.0, 17.0), platform == ModernPlatformStyle::Windows10 ? 1.5 : 3.5,
                              platform == ModernPlatformStyle::Windows10 ? 1.5 : 3.5);
        } else {
            QPainterPath tri;
            tri.moveTo(cx - 6.5, cy - 10.5);
            tri.lineTo(cx + 11.5, cy);
            tri.lineTo(cx - 6.5, cy + 10.5);
            tri.closeSubpath();
            p.drawPath(tri);
        }
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent* event) override
    {
        m_hovered = true;
        update();
        QAbstractButton::enterEvent(event);
    }
#else
    void enterEvent(QEvent* event) override
    {
        m_hovered = true;
        update();
        QAbstractButton::enterEvent(event);
    }
#endif

    void leaveEvent(QEvent* event) override
    {
        m_hovered = false;
        update();
        QAbstractButton::leaveEvent(event);
    }

   private:
    bool m_running = false;
    bool m_hovered = false;
};
}  // namespace

LiquidGlassInspectorPanel::LiquidGlassInspectorPanel(QWidget* parent) : QWidget(parent)
{
    setFixedWidth(245);
    setAttribute(Qt::WA_TranslucentBackground);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 40, 16, 16);
    root->setSpacing(0);

    m_iconBtn = new RoundedIconButton(this);
    m_iconBtn->setToolTip(tr("Change Icon"));
    connect(m_iconBtn, &QAbstractButton::clicked, this, &LiquidGlassInspectorPanel::changeIconRequested);
    root->addWidget(m_iconBtn, 0, Qt::AlignHCenter);

    root->addSpacing(12);

    m_titleLabel = new QLabel(tr("No Instance Selected"), this);
    m_titleLabel->setAlignment(Qt::AlignCenter);
    m_titleLabel->setWordWrap(true);
    m_titleLabel->installEventFilter(this);
    QFont titleFont = m_titleLabel->font();
    titleFont.setPointSizeF(20.0);
    titleFont.setWeight(QFont::Bold);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setStyleSheet(QStringLiteral("color: #F5F5F7; background: transparent;"));
    root->addWidget(m_titleLabel);

    root->addSpacing(18);

    auto* transportRow = new QHBoxLayout();
    transportRow->setSpacing(15);
    transportRow->setAlignment(Qt::AlignCenter);

    m_moreAnchor = new QWidget(this);
    m_moreAnchor->setFixedSize(38, 38);
    m_moreAnchor->setAttribute(Qt::WA_TranslucentBackground);
    m_moreAnchor->setAttribute(Qt::WA_TransparentForMouseEvents);
    transportRow->addWidget(m_moreAnchor);

    m_moreBtn = new LiquidGlassIconButton(LiquidGlassGlyph::MoreDots, LiquidGlassIconButton::ButtonStyle::GlassCircle, this);
    m_moreBtn->setFixedSize(38, 38);
    m_moreBtn->setToolTip(tr("More instance actions"));
    transportRow->addWidget(m_moreBtn);

    m_playAnchor = new QWidget(this);
    m_playAnchor->setFixedSize(68, 72);
    m_playAnchor->setAttribute(Qt::WA_TranslucentBackground);
    m_playAnchor->setAttribute(Qt::WA_TransparentForMouseEvents);
    transportRow->addWidget(m_playAnchor);

    auto* hexBtn = new HexagonLaunchButton(this);
    connect(hexBtn, &QAbstractButton::clicked, this, &LiquidGlassInspectorPanel::launchRequested);
    m_playHexBtn = hexBtn;
    transportRow->addWidget(m_playHexBtn);

    m_killAnchor = new QWidget(this);
    m_killAnchor->setFixedSize(38, 38);
    m_killAnchor->setAttribute(Qt::WA_TranslucentBackground);
    m_killAnchor->setAttribute(Qt::WA_TransparentForMouseEvents);
    transportRow->addWidget(m_killAnchor);

    m_killBtn = new LiquidGlassIconButton(LiquidGlassGlyph::KillHex, LiquidGlassIconButton::ButtonStyle::GlassCircle, this);
    m_killBtn->setFixedSize(38, 38);
    m_killBtn->setToolTip(tr("Kill"));
    connect(m_killBtn, &QAbstractButton::clicked, this, &LiquidGlassInspectorPanel::killRequested);
    transportRow->addWidget(m_killBtn);

    syncPlatformButtons();

    root->addLayout(transportRow);
    root->addSpacing(26);

    auto* grid = new QGridLayout();
    grid->setHorizontalSpacing(6);
    grid->setVerticalSpacing(14);

    auto makeGridBtn = [this](LiquidGlassGlyph g, const QString& label, const QColor& glyphCol = QColor(146, 227, 88)) {
        auto* btn = new LiquidGlassIconButton(g, LiquidGlassIconButton::ButtonStyle::GridAction, this);
        btn->setText(label);
        btn->setGlyphColor(glyphCol);
        const bool isMac = (activeModernPlatformStyle() == ModernPlatformStyle::MacOS);
        btn->setFixedSize(isMac ? 66 : 72, isMac ? 58 : 64);
        return btn;
    };

    m_editBtn = makeGridBtn(LiquidGlassGlyph::EditHex, tr("Edit"));
    m_folderBtn = makeGridBtn(LiquidGlassGlyph::Folder, tr("Folder"));
    m_exportBtn = makeGridBtn(LiquidGlassGlyph::Export, tr("Export"));
    m_duplicateBtn = makeGridBtn(LiquidGlassGlyph::DuplicateHex, tr("Duplicate"));
    m_shortcutBtn = makeGridBtn(LiquidGlassGlyph::Shortcut, tr("Create\nshortcut"));
    m_deleteBtn = makeGridBtn(LiquidGlassGlyph::DeleteTrash, tr("Delete"), QColor(255, 91, 91));

    connect(m_editBtn, &QAbstractButton::clicked, this, &LiquidGlassInspectorPanel::editRequested);
    connect(m_folderBtn, &QAbstractButton::clicked, this, &LiquidGlassInspectorPanel::folderRequested);
    connect(m_exportBtn, &QAbstractButton::clicked, this, &LiquidGlassInspectorPanel::exportRequested);
    connect(m_duplicateBtn, &QAbstractButton::clicked, this, &LiquidGlassInspectorPanel::duplicateRequested);
    connect(m_shortcutBtn, &QAbstractButton::clicked, this, &LiquidGlassInspectorPanel::shortcutRequested);
    connect(m_deleteBtn, &QAbstractButton::clicked, this, &LiquidGlassInspectorPanel::deleteRequested);

    grid->addWidget(m_editBtn, 0, 0, Qt::AlignCenter);
    grid->addWidget(m_folderBtn, 0, 1, Qt::AlignCenter);
    grid->addWidget(m_exportBtn, 0, 2, Qt::AlignCenter);
    grid->addWidget(m_duplicateBtn, 1, 0, Qt::AlignCenter);
    grid->addWidget(m_shortcutBtn, 1, 1, Qt::AlignCenter);
    grid->addWidget(m_deleteBtn, 1, 2, Qt::AlignCenter);

    root->addLayout(grid);
    root->addStretch(1);

    auto makeMetaLabel = [this](const QColor& col, bool medium) {
        auto* lbl = new QLabel(this);
        lbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        QFont f = lbl->font();
        f.setPointSizeF(medium ? 12.0 : 11.5);
        f.setWeight(medium ? QFont::Medium : QFont::Normal);
        lbl->setFont(f);
        lbl->setStyleSheet(QStringLiteral("color: %1; background: transparent;").arg(col.name()));
        return lbl;
    };

    m_versionLabel = makeMetaLabel(QColor(242, 242, 247), true);
    m_lastPlayedLabel = makeMetaLabel(QColor(142, 142, 147), false);
    m_lastDurationLabel = makeMetaLabel(QColor(142, 142, 147), false);
    m_totalPlayedLabel = makeMetaLabel(QColor(142, 142, 147), false);
    m_totalPlaytimeLabel = makeMetaLabel(QColor(142, 142, 147), false);

    root->addWidget(m_versionLabel);
    root->addSpacing(2);
    root->addWidget(m_lastPlayedLabel);
    root->addWidget(m_lastDurationLabel);
    root->addWidget(m_totalPlayedLabel);
    root->addWidget(m_totalPlaytimeLabel);

    refreshPlatformColors();
    setInstance(nullptr, QIcon(), QString(), tr("Total playtime: 0s"));
}

void LiquidGlassInspectorPanel::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
        refreshPlatformColors();
    }
}

void LiquidGlassInspectorPanel::refreshPlatformColors()
{
    const bool isMac = (activeModernPlatformStyle() == ModernPlatformStyle::MacOS);
    const QColor primary = isMac ? QColor(245, 245, 247) : palette().color(QPalette::WindowText);
    QColor secondary = isMac ? QColor(142, 142, 147) : palette().color(QPalette::WindowText);
    if (!isMac) {
        secondary.setAlpha(155);
    }

    if (m_titleLabel) {
        m_titleLabel->setStyleSheet(QStringLiteral("color: %1; background: transparent;").arg(primary.name()));
    }
    if (m_versionLabel) {
        m_versionLabel->setStyleSheet(QStringLiteral("color: %1; background: transparent;").arg(primary.name()));
    }
    const QString secCss = QStringLiteral("color: %1; background: transparent;").arg(secondary.name(QColor::HexArgb));
    for (QLabel* lbl : { m_lastPlayedLabel, m_lastDurationLabel, m_totalPlayedLabel, m_totalPlaytimeLabel }) {
        if (lbl) {
            lbl->setStyleSheet(secCss);
        }
    }
}

bool LiquidGlassInspectorPanel::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_titleLabel && event->type() == QEvent::MouseButtonDblClick && m_hasInstance) {
        emit renameRequested();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void LiquidGlassInspectorPanel::setInstance(BaseInstance* instance,
                                        const QIcon& icon,
                                        const QString& versionText,
                                        const QString& totalPlaytimeText)
{
    m_hasInstance = (instance != nullptr);
    setInstanceIcon(icon);

    m_iconBtn->setEnabled(m_hasInstance);
    m_editBtn->setEnabled(m_hasInstance);
    m_folderBtn->setEnabled(m_hasInstance);
    m_exportBtn->setEnabled(m_hasInstance);
    m_duplicateBtn->setEnabled(m_hasInstance);
    m_shortcutBtn->setEnabled(m_hasInstance);
    m_deleteBtn->setEnabled(m_hasInstance);
    if (m_moreBtn)
        m_moreBtn->setEnabled(m_hasInstance);
    if (m_playHexBtn)
        m_playHexBtn->setEnabled(m_hasInstance);
    if (m_killBtn)
        m_killBtn->setEnabled(m_hasInstance && m_isRunning);

    if (!instance) {
        m_titleLabel->setText(tr("No Instance"));
        m_isRunning = false;
        m_versionLabel->setText(QString());
        m_lastPlayedLabel->setText(QString());
        m_lastDurationLabel->setText(QString());
        m_totalPlayedLabel->setText(QString());
        m_totalPlaytimeLabel->setText(totalPlaytimeText);
        return;
    }

    m_titleLabel->setText(instance->name());
    setRunningState(instance->isRunning());

    m_versionLabel->setText(versionText);

    const qint64 lastLaunchMs = instance->lastLaunch();
    if (lastLaunchMs > 0) {
        const QDateTime dt = QDateTime::fromMSecsSinceEpoch(lastLaunchMs);
        m_lastPlayedLabel->setText(tr("Last played: %1").arg(QLocale().toString(dt, QLocale::ShortFormat)));
        m_lastPlayedLabel->setVisible(true);
    } else {
        m_lastPlayedLabel->setText(tr("Never played"));
        m_lastPlayedLabel->setVisible(true);
    }

    const int64_t lastDuration = instance->lastTimePlayed();
    if (lastDuration > 0) {
        m_lastDurationLabel->setText(tr("for %1").arg(Time::prettifyDuration(lastDuration)));
        m_lastDurationLabel->setVisible(true);
    } else {
        m_lastDurationLabel->setVisible(false);
    }

    const int64_t totalPlayed = instance->totalTimePlayed();
    m_totalPlayedLabel->setText(tr("Total played: %1").arg(Time::prettifyDuration(totalPlayed)));
    m_totalPlaytimeLabel->setText(totalPlaytimeText);
}

void LiquidGlassInspectorPanel::setInstanceIcon(const QIcon& icon)
{
    m_currentIcon = icon;
    if (auto* btn = static_cast<RoundedIconButton*>(m_iconBtn)) {
        btn->setDisplayIcon(icon);
    }
}

void LiquidGlassInspectorPanel::setTotalPlaytimeText(const QString& text)
{
    m_totalPlaytimeLabel->setText(text);
}

void LiquidGlassInspectorPanel::setRunningState(bool running)
{
    m_isRunning = running;
    if (auto* hexBtn = static_cast<HexagonLaunchButton*>(m_playHexBtn)) {
        hexBtn->setRunning(running);
    }
    if (m_killBtn) {
        m_killBtn->setEnabled(m_hasInstance && m_isRunning);
    }
}

void LiquidGlassInspectorPanel::setMoreMenu(QMenu* menu)
{
    m_moreMenu = menu;
    if (m_moreBtn) {
        m_moreBtn->setMenu(menu);
    }
}

void LiquidGlassInspectorPanel::syncPlatformButtons()
{
    const bool useNativeOverlay = (activeModernPlatformStyle() == ModernPlatformStyle::MacOS);
    if (m_moreAnchor)
        m_moreAnchor->setVisible(useNativeOverlay);
    if (m_playAnchor)
        m_playAnchor->setVisible(useNativeOverlay);
    if (m_killAnchor)
        m_killAnchor->setVisible(useNativeOverlay);
    if (m_moreBtn)
        m_moreBtn->setVisible(!useNativeOverlay);
    if (m_playHexBtn)
        m_playHexBtn->setVisible(!useNativeOverlay);
    if (m_killBtn)
        m_killBtn->setVisible(!useNativeOverlay);
}

void LiquidGlassInspectorPanel::setFolderMenu(QMenu* menu)
{
    m_folderBtn->setMenu(menu);
}

void LiquidGlassInspectorPanel::setExportMenu(QMenu* menu)
{
    m_exportBtn->setMenu(menu);
}

#ifdef Q_OS_MACOS
QList<MacLiquidGlass::NativeButtonSpec> LiquidGlassInspectorPanel::collectNativeButtons(QWidget* rootWindow) const
{
    QList<MacLiquidGlass::NativeButtonSpec> buttons;
    if (!rootWindow || !isVisible()) {
        return buttons;
    }

    auto mapRect = [rootWindow](const QWidget* w) -> QRect {
        if (!w || !w->isVisible()) {
            return QRect();
        }
        return QRect(w->mapTo(rootWindow, QPoint(0, 0)), w->size());
    };

    MacLiquidGlass::NativeButtonSpec moreSpec;
    moreSpec.id = QStringLiteral("inspector_more");
    moreSpec.kind = MacLiquidGlass::NativeButtonKind::GlassCircle;
    moreSpec.rect = mapRect(m_moreAnchor);
    moreSpec.symbolName = QStringLiteral("ellipsis");
    moreSpec.toolTip = tr("More instance actions");
    moreSpec.enabled = m_hasInstance;
    moreSpec.popupMenu = m_moreMenu;
    buttons.append(moreSpec);

    MacLiquidGlass::NativeButtonSpec playSpec;
    playSpec.id = QStringLiteral("inspector_play");
    playSpec.kind = MacLiquidGlass::NativeButtonKind::HexGlassProminent;
    playSpec.rect = mapRect(m_playAnchor);
    playSpec.symbolName = m_isRunning ? QStringLiteral("stop.fill") : QStringLiteral("play.fill");
    playSpec.tint = !m_hasInstance ? QColor(146, 227, 88, 120)
                                   : (m_isRunning ? QColor(255, 91, 91, 255) : QColor(146, 227, 88, 255));
    playSpec.glyphColor = m_isRunning ? QColor(255, 255, 255) : QColor(20, 24, 16);
    playSpec.toolTip = m_isRunning ? tr("Kill") : tr("Launch");
    playSpec.enabled = m_hasInstance;
    playSpec.onClick = [this] { emit const_cast<LiquidGlassInspectorPanel*>(this)->launchRequested(); };
    buttons.append(playSpec);

    MacLiquidGlass::NativeButtonSpec killSpec;
    killSpec.id = QStringLiteral("inspector_kill");
    killSpec.kind = MacLiquidGlass::NativeButtonKind::GlassCircle;
    killSpec.rect = mapRect(m_killAnchor);
    killSpec.symbolName = QStringLiteral("prism.killHex");
    killSpec.toolTip = tr("Kill");
    killSpec.enabled = m_hasInstance && m_isRunning;
    killSpec.onClick = [this] { emit const_cast<LiquidGlassInspectorPanel*>(this)->killRequested(); };
    buttons.append(killSpec);

    return buttons;
}
#endif
