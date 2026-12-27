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

#include "ModernChromeWidgets.h"

#include <QEnterEvent>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <numbers>

#ifdef Q_OS_WIN
#include "ui/win/WinFluent.h"
#include "ui/win/WinXamlIslands.h"
#endif

ModernPlatformStyle activeModernPlatformStyle()
{
    static const QByteArray overrideVal = qgetenv("PRISM_MODERN_STYLE").trimmed().toLower();
    if (overrideVal == "win10" || overrideVal == "windows10") {
        return ModernPlatformStyle::Windows10;
    }
    if (overrideVal == "win11" || overrideVal == "windows11" || overrideVal == "windows" || overrideVal == "win") {
        return ModernPlatformStyle::Windows11;
    }
    if (overrideVal == "linux") {
        return ModernPlatformStyle::LinuxNative;
    }
    if (overrideVal == "macos" || overrideVal == "mac") {
        return ModernPlatformStyle::MacOS;
    }
#if defined(Q_OS_WIN)
    return WinFluent::isWindows11() ? ModernPlatformStyle::Windows11 : ModernPlatformStyle::Windows10;
#elif defined(Q_OS_LINUX)
    return ModernPlatformStyle::LinuxNative;
#else
    return ModernPlatformStyle::MacOS;
#endif
}

bool isWindowsModernStyle(ModernPlatformStyle style)
{
    return style == ModernPlatformStyle::Windows10 || style == ModernPlatformStyle::Windows11;
}

bool isModernDarkPalette(const QPalette& pal)
{
    return pal.color(QPalette::Window).lightness() < 128;
}

namespace {

enum class ChromeGlyph {
    Add,
    Folder,
    Settings,
    News,
    Update,
    Cat,
    Help,
    Play,
    Restart,
    KillHex,
};

void drawChromeGlyph(QPainter& p, ChromeGlyph glyph, const QRectF& r, const QColor& color)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.55, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    const QPointF c = r.center();
    const qreal s = std::min(r.width(), r.height());

    switch (glyph) {
        case ChromeGlyph::Add: {
            const qreal d = s * 0.24;
            p.drawLine(QPointF(c.x() - d, c.y()), QPointF(c.x() + d, c.y()));
            p.drawLine(QPointF(c.x(), c.y() - d), QPointF(c.x(), c.y() + d));
            break;
        }
        case ChromeGlyph::Folder: {
            QPainterPath path;
            const qreal w = s * 0.56;
            const qreal h = s * 0.44;
            const qreal x = c.x() - w * 0.5;
            const qreal y = c.y() - h * 0.5;
            path.moveTo(x, y + 2);
            path.lineTo(x + w * 0.36, y + 2);
            path.lineTo(x + w * 0.48, y + h * 0.22);
            path.lineTo(x + w, y + h * 0.22);
            path.lineTo(x + w, y + h);
            path.lineTo(x, y + h);
            path.closeSubpath();
            p.drawPath(path);
            break;
        }
        case ChromeGlyph::Settings: {
            p.drawEllipse(c, s * 0.14, s * 0.14);
            for (int i = 0; i < 8; ++i) {
                const qreal ang = (std::numbers::pi / 4.0) * i;
                p.drawLine(QPointF(c.x() + s * 0.21 * std::cos(ang), c.y() + s * 0.21 * std::sin(ang)),
                           QPointF(c.x() + s * 0.30 * std::cos(ang), c.y() + s * 0.30 * std::sin(ang)));
            }
            break;
        }
        case ChromeGlyph::News: {
            const QRectF box(c.x() - s * 0.25, c.y() - s * 0.25, s * 0.50, s * 0.50);
            p.drawRoundedRect(box, 1.8, 1.8);
            p.drawLine(QPointF(box.left() + 3, box.top() + 4.5), QPointF(box.right() - 3, box.top() + 4.5));
            p.drawLine(QPointF(box.left() + 3, box.center().y()), QPointF(box.right() - 3, box.center().y()));
            p.drawLine(QPointF(box.left() + 3, box.bottom() - 4.0), QPointF(box.center().x() + 1, box.bottom() - 4.0));
            break;
        }
        case ChromeGlyph::Update: {
            const QRectF arcR(c.x() - s * 0.24, c.y() - s * 0.24, s * 0.48, s * 0.48);
            p.drawArc(arcR, 35 * 16, 290 * 16);
            QPainterPath arr;
            const QPointF tip(c.x() + s * 0.19, c.y() - s * 0.15);
            arr.moveTo(tip.x() - 3.5, tip.y() - 0.5);
            arr.lineTo(tip.x() + 0.5, tip.y() + 0.8);
            arr.lineTo(tip.x() + 0.8, tip.y() - 3.4);
            p.drawPath(arr);
            break;
        }
        case ChromeGlyph::Cat: {
            QPainterPath cat;
            cat.moveTo(c.x() - s * 0.22, c.y() - s * 0.04);
            cat.lineTo(c.x() - s * 0.22, c.y() - s * 0.28);
            cat.lineTo(c.x() - s * 0.08, c.y() - s * 0.16);
            cat.lineTo(c.x() + s * 0.08, c.y() - s * 0.16);
            cat.lineTo(c.x() + s * 0.22, c.y() - s * 0.28);
            cat.lineTo(c.x() + s * 0.22, c.y() - s * 0.04);
            cat.quadTo(QPointF(c.x() + s * 0.24, c.y() + s * 0.24), QPointF(c.x(), c.y() + s * 0.26));
            cat.quadTo(QPointF(c.x() - s * 0.24, c.y() + s * 0.24), QPointF(c.x() - s * 0.22, c.y() - s * 0.04));
            p.drawPath(cat);
            break;
        }
        case ChromeGlyph::Help: {
            p.drawEllipse(c, s * 0.28, s * 0.28);
            QFont f = p.font();
            f.setPointSizeF(std::max(7.5, s * 0.34));
            f.setWeight(QFont::DemiBold);
            p.setFont(f);
            p.drawText(r, Qt::AlignCenter, QStringLiteral("?"));
            break;
        }
        case ChromeGlyph::Play: {
            p.setPen(Qt::NoPen);
            p.setBrush(color);
            QPainterPath tri;
            tri.moveTo(c.x() - s * 0.15, c.y() - s * 0.22);
            tri.lineTo(c.x() + s * 0.24, c.y());
            tri.lineTo(c.x() - s * 0.15, c.y() + s * 0.22);
            tri.closeSubpath();
            p.drawPath(tri);
            break;
        }
        case ChromeGlyph::Restart: {
            const QRectF arcR(c.x() - s * 0.24, c.y() - s * 0.24, s * 0.48, s * 0.48);
            p.drawArc(arcR, 40 * 16, 290 * 16);
            QPainterPath arrow;
            const QPointF tip(c.x() + s * 0.18, c.y() - s * 0.16);
            arrow.moveTo(tip.x() - 4.0, tip.y() - 0.5);
            arrow.lineTo(tip.x() + 0.5, tip.y() + 1.0);
            arrow.lineTo(tip.x() + 1.0, tip.y() - 3.8);
            p.drawPath(arrow);
            break;
        }
        case ChromeGlyph::KillHex: {
            QPainterPath hex;
            const qreal rad = s * 0.30;
            for (int i = 0; i < 6; ++i) {
                const qreal ang = (std::numbers::pi / 3.0) * i - std::numbers::pi / 2.0;
                const QPointF pt(c.x() + rad * std::cos(ang), c.y() + rad * std::sin(ang));
                if (i == 0)
                    hex.moveTo(pt);
                else
                    hex.lineTo(pt);
            }
            hex.closeSubpath();
            p.drawPath(hex);
            const qreal d = s * 0.11;
            p.drawLine(QPointF(c.x() - d, c.y() - d), QPointF(c.x() + d, c.y() + d));
            p.drawLine(QPointF(c.x() + d, c.y() - d), QPointF(c.x() - d, c.y() + d));
            break;
        }
    }

    p.restore();
}

QIcon makeTintedGlyphIcon(ChromeGlyph glyph, const QColor& color, int size = 18)
{
    QPixmap pm(size * 2, size * 2);
    pm.setDevicePixelRatio(2.0);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    drawChromeGlyph(p, glyph, QRectF(0, 0, size, size), color);
    p.end();
    return QIcon(pm);
}

class WinCommandBarButton : public QAbstractButton {
   public:
    enum class Variant {
        Command,
        Accent,
        Secondary,
    };

    explicit WinCommandBarButton(ChromeGlyph glyph, const QString& label, Variant variant, QWidget* parent = nullptr)
        : QAbstractButton(parent), m_glyph(glyph), m_variant(variant)
    {
        setText(label);
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_TranslucentBackground);
        setFocusPolicy(Qt::NoFocus);
        setMouseTracking(true);
        setFixedHeight(variant == Variant::Command ? 30 : 32);
    }

    void setGlyph(ChromeGlyph glyph)
    {
        m_glyph = glyph;
        update();
    }

    void setDropdownMenu(QMenu* menu)
    {
        m_dropdownMenu = menu;
        updateGeometry();
        update();
    }

    QSize sizeHint() const override
    {
        const QFontMetrics fm(font());
        const int textW = text().isEmpty() ? 0 : fm.horizontalAdvance(text());
        int w = 10 + 18 + (textW > 0 ? 6 + textW : 0) + (m_dropdownMenu ? 16 : 0) + 10;
        if (text().isEmpty() && !m_dropdownMenu) {
            w = 32;
        }
        return QSize(w, height());
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const bool isWin11 = (activeModernPlatformStyle() == ModernPlatformStyle::Windows11);
        const bool isDark = isModernDarkPalette(palette());
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        const qreal radius = isWin11 ? 4.0 : 0.0;

        if (!isEnabled()) {
            p.setOpacity(0.42);
        }

        const QColor fgDefault = palette().color(QPalette::WindowText);

        if (m_variant == Variant::Accent) {
            QColor base = isDark ? QColor(146, 227, 88) : QColor(63, 140, 24);
            if (isDown()) {
                base = base.darker(114);
            } else if (m_hovered) {
                base = base.lighter(isDark ? 108 : 112);
            }
            if (isWin11) {
                QLinearGradient borderGrad(r.topLeft(), r.bottomLeft());
                borderGrad.setColorAt(0.0, QColor(255, 255, 255, 70));
                borderGrad.setColorAt(1.0, QColor(0, 0, 0, 65));
                p.setPen(QPen(borderGrad, 1.0));
            } else {
                p.setPen(QPen(m_hovered ? QColor(255, 255, 255, 165) : base.darker(118), 1.0));
            }
            p.setBrush(base);
            p.drawRoundedRect(r, radius, radius);

            const QColor accentFg = isDark ? QColor(20, 24, 16) : QColor(255, 255, 255);
            drawLabelAndGlyph(p, r, accentFg);
            return;
        }

        if (m_variant == Variant::Secondary) {
            QColor bg = isDark ? QColor(255, 255, 255, 15) : QColor(255, 255, 255, 210);
            if (isDown()) {
                bg = isDark ? QColor(255, 255, 255, 10) : QColor(0, 0, 0, 14);
            } else if (m_hovered) {
                bg = isDark ? QColor(255, 255, 255, 24) : QColor(0, 0, 0, 8);
            }
            QColor border = isDark ? QColor(255, 255, 255, m_hovered ? 52 : 28) : QColor(0, 0, 0, m_hovered ? 65 : 34);
            p.setPen(QPen(border, 1.0));
            p.setBrush(bg);
            p.drawRoundedRect(r, radius, radius);
            drawLabelAndGlyph(p, r, fgDefault);
            return;
        }

        // Variant::Command — transparent at rest, subtle Fluent or sharp Win10 Reveal plate on hover/checked
        const bool active = isCheckable() && isChecked();
        if (active || m_hovered || isDown()) {
            QColor bg;
            if (active) {
                bg = isDark ? QColor(146, 227, 88, 52) : QColor(63, 140, 24, 34);
            } else if (isDown()) {
                bg = isDark ? QColor(255, 255, 255, 14) : QColor(0, 0, 0, 18);
            } else {
                bg = isDark ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 12);
            }
            QColor border = Qt::transparent;
            if (!isWin11 && m_hovered) {
                border = isDark ? QColor(255, 255, 255, 68) : QColor(0, 0, 0, 58);
            } else if (active) {
                border = isDark ? QColor(146, 227, 88, 120) : QColor(63, 140, 24, 110);
            }
            p.setPen(border == Qt::transparent ? Qt::NoPen : QPen(border, 1.0));
            p.setBrush(bg);
            p.drawRoundedRect(r, radius, radius);
        }

        const QColor glyphFg = active ? (isDark ? QColor(146, 227, 88) : QColor(45, 115, 16)) : fgDefault;
        drawLabelAndGlyph(p, r, glyphFg);
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        if (m_dropdownMenu && event->button() == Qt::LeftButton && isEnabled()) {
            m_dropdownMenu->popup(mapToGlobal(QPoint(0, height() + 2)));
            event->accept();
            return;
        }
        QAbstractButton::mousePressEvent(event);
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
    void drawLabelAndGlyph(QPainter& p, const QRectF& r, const QColor& fg)
    {
        if (text().isEmpty() && !m_dropdownMenu) {
            drawChromeGlyph(p, m_glyph, r, fg);
            return;
        }

        qreal x = r.left() + 10.0;
        const QRectF iconRect(x, r.top() + (r.height() - 18.0) * 0.5, 18.0, 18.0);
        drawChromeGlyph(p, m_glyph, iconRect, fg);
        x = iconRect.right() + 6.0;

        if (!text().isEmpty()) {
            QFont f = font();
            f.setPointSizeF(12.0);
            f.setWeight(m_variant == Variant::Accent ? QFont::DemiBold : QFont::Normal);
            p.setFont(f);
            p.setPen(fg);
            const qreal rightPad = m_dropdownMenu ? 20.0 : 8.0;
            const QRectF textRect(x, r.top(), std::max(0.0, r.right() - rightPad - x), r.height());
            p.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text());
        }

        if (m_dropdownMenu) {
            p.setPen(QPen(fg, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            const QPointF ch(r.right() - 11.0, r.center().y() + 0.5);
            p.drawLine(QPointF(ch.x() - 3.0, ch.y() - 1.4), QPointF(ch.x(), ch.y() + 1.6));
            p.drawLine(QPointF(ch.x(), ch.y() + 1.6), QPointF(ch.x() + 3.0, ch.y() - 1.4));
        }
    }

    ChromeGlyph m_glyph;
    Variant m_variant;
    QPointer<QMenu> m_dropdownMenu;
    bool m_hovered = false;
};

class WinAccentSplitButton : public QAbstractButton {
   public:
    explicit WinAccentSplitButton(QWidget* parent = nullptr) : QAbstractButton(parent)
    {
        setCursor(Qt::PointingHandCursor);
        setAttribute(Qt::WA_TranslucentBackground);
        setFocusPolicy(Qt::NoFocus);
        setMouseTracking(true);
        setFixedHeight(32);
    }

    void setRunning(bool running)
    {
        m_running = running;
        setText(running ? tr("Restart") : tr("Launch"));
        updateGeometry();
        update();
    }

    void setMenu(QMenu* menu) { m_menu = menu; }
    void setMenuCallback(std::function<void()> cb) { m_menuCb = std::move(cb); }

    QSize sizeHint() const override
    {
        const QFontMetrics fm(font());
        return QSize(10 + 18 + 6 + fm.horizontalAdvance(text()) + 10 + 26, 32);
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const bool isWin11 = (activeModernPlatformStyle() == ModernPlatformStyle::Windows11);
        const bool isDark = isModernDarkPalette(palette());
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        const qreal radius = isWin11 ? 4.0 : 0.0;

        if (!isEnabled()) {
            p.setOpacity(0.42);
        }

        QColor base = isDark ? QColor(146, 227, 88) : QColor(63, 140, 24);
        if (isDown()) {
            base = base.darker(114);
        } else if (m_hovered) {
            base = base.lighter(isDark ? 108 : 112);
        }

        if (isWin11) {
            QLinearGradient borderGrad(r.topLeft(), r.bottomLeft());
            borderGrad.setColorAt(0.0, QColor(255, 255, 255, 70));
            borderGrad.setColorAt(1.0, QColor(0, 0, 0, 65));
            p.setPen(QPen(borderGrad, 1.0));
        } else {
            p.setPen(QPen(m_hovered ? QColor(255, 255, 255, 165) : base.darker(118), 1.0));
        }
        p.setBrush(base);
        p.drawRoundedRect(r, radius, radius);

        const qreal divX = r.right() - 26.0;
        const QColor fg = isDark ? QColor(20, 24, 16) : QColor(255, 255, 255);

        // Internal split divider
        p.setPen(QPen(QColor(fg.red(), fg.green(), fg.blue(), 65), 1.0));
        p.drawLine(QPointF(divX, r.top() + 5.0), QPointF(divX, r.bottom() - 5.0));

        const QRectF iconRect(r.left() + 9.0, r.top() + (r.height() - 18.0) * 0.5, 18.0, 18.0);
        drawChromeGlyph(p, m_running ? ChromeGlyph::Restart : ChromeGlyph::Play, iconRect, fg);

        QFont f = font();
        f.setPointSizeF(12.0);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.setPen(fg);
        p.drawText(QRectF(iconRect.right() + 5.0, r.top(), divX - iconRect.right() - 8.0, r.height()),
                   Qt::AlignVCenter | Qt::AlignLeft, text());

        p.setPen(QPen(fg, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const QPointF ch(divX + 13.0, r.center().y() + 0.5);
        p.drawLine(QPointF(ch.x() - 3.2, ch.y() - 1.5), QPointF(ch.x(), ch.y() + 1.6));
        p.drawLine(QPointF(ch.x(), ch.y() + 1.6), QPointF(ch.x() + 3.2, ch.y() - 1.5));
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        if (!isEnabled()) {
            return;
        }
        if (event->button() == Qt::RightButton || event->position().x() >= width() - 26.0) {
            if (m_menu) {
                m_menu->popup(mapToGlobal(QPoint(0, height() + 2)));
            } else if (m_menuCb) {
                m_menuCb();
            }
            event->accept();
            return;
        }
        QAbstractButton::mousePressEvent(event);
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
    QPointer<QMenu> m_menu;
    std::function<void()> m_menuCb;
};

}  // namespace

// ============================================================================
// ModernMainTopBar
// ============================================================================

ModernMainTopBar::ModernMainTopBar(QWidget* parent) : QWidget(parent)
{
    setFixedHeight(46);
    setAttribute(Qt::WA_TranslucentBackground);

    auto* layout = new QHBoxLayout(this);

#ifdef Q_OS_WIN
    if (isWindowsModernStyle()) {
        WinXamlIslands::MainCommandBarCallbacks cb;
        cb.onAddInstance = [this] { emit addInstanceClicked(); };
        cb.onSettings = [this] { emit settingsClicked(); };
        cb.onNews = [this] { emit newsClicked(); };
        cb.onUpdate = [this] { emit updateClicked(); };
        cb.onCatToggled = [this](bool checked) { emit catToggled(checked); };
        cb.onFolders = [this](QPoint globalPos) {
            if (m_foldersMenu) {
                m_foldersMenu->popup(globalPos);
            }
        };
        cb.onHelp = [this](QPoint globalPos) {
            if (m_helpMenu) {
                m_helpMenu->popup(globalPos);
            }
        };
        m_xamlHost = WinXamlIslands::createMainCommandBar(cb, this);
        if (m_xamlHost) {
            layout->setContentsMargins(0, 0, 0, 0);
            layout->addWidget(m_xamlHost);
            return;
        }
    }
#endif

    const ModernPlatformStyle style = activeModernPlatformStyle();
    if (style == ModernPlatformStyle::LinuxNative) {
        layout->setContentsMargins(10, 6, 10, 6);
        layout->setSpacing(6);

        auto* addBtn = new QPushButton(tr("Add Instance"), this);
        addBtn->setFixedHeight(32);
        addBtn->setToolTip(tr("Add Instance"));
        connect(addBtn, &QAbstractButton::clicked, this, &ModernMainTopBar::addInstanceClicked);
        m_addBtn = addBtn;
        layout->addWidget(addBtn);

        auto* newsBtn = new QToolButton(this);
        newsBtn->setAutoRaise(true);
        newsBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        newsBtn->setText(tr("News"));
        newsBtn->setFixedHeight(32);
        connect(newsBtn, &QAbstractButton::clicked, this, &ModernMainTopBar::newsClicked);
        m_newsBtn = newsBtn;
        layout->addWidget(newsBtn);

        layout->addStretch(1);

        auto* foldersBtn = new QToolButton(this);
        foldersBtn->setAutoRaise(true);
        foldersBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        foldersBtn->setPopupMode(QToolButton::InstantPopup);
        foldersBtn->setText(tr("Folders"));
        foldersBtn->setFixedHeight(32);
        m_foldersBtn = foldersBtn;
        layout->addWidget(foldersBtn);

        auto* settingsBtn = new QToolButton(this);
        settingsBtn->setAutoRaise(true);
        settingsBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        settingsBtn->setText(tr("Settings"));
        settingsBtn->setFixedHeight(32);
        connect(settingsBtn, &QAbstractButton::clicked, this, &ModernMainTopBar::settingsClicked);
        m_settingsBtn = settingsBtn;
        layout->addWidget(settingsBtn);

        auto* updateBtn = new QToolButton(this);
        updateBtn->setAutoRaise(true);
        updateBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        updateBtn->setText(tr("Update"));
        updateBtn->setFixedHeight(32);
        connect(updateBtn, &QAbstractButton::clicked, this, &ModernMainTopBar::updateClicked);
        m_updateBtn = updateBtn;
        layout->addWidget(updateBtn);

        auto* catBtn = new QToolButton(this);
        catBtn->setAutoRaise(true);
        catBtn->setCheckable(true);
        catBtn->setFixedSize(32, 32);
        catBtn->setToolTip(tr("Toggle cat"));
        connect(catBtn, &QAbstractButton::toggled, this, &ModernMainTopBar::catToggled);
        m_catBtn = catBtn;
        layout->addWidget(catBtn);

        auto* helpBtn = new QToolButton(this);
        helpBtn->setAutoRaise(true);
        helpBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        helpBtn->setPopupMode(QToolButton::InstantPopup);
        helpBtn->setText(tr("Help"));
        helpBtn->setFixedHeight(32);
        m_helpBtn = helpBtn;
        layout->addWidget(helpBtn);

        refreshLinuxIcons();
        return;
    }

    // Windows 11 / Windows 10 native CommandBar (Qt fallback on MinGW / macOS preview)
    layout->setContentsMargins(12, 6, 12, 6);
    layout->setSpacing(4);

    auto* addBtn = new WinCommandBarButton(ChromeGlyph::Add, tr("Add Instance"), WinCommandBarButton::Variant::Accent, this);
    addBtn->setToolTip(tr("Add Instance"));
    connect(addBtn, &QAbstractButton::clicked, this, &ModernMainTopBar::addInstanceClicked);
    m_addBtn = addBtn;
    layout->addWidget(addBtn);

    auto* sep = new QFrame(this);
    sep->setFixedSize(1, 20);
    sep->setStyleSheet(QStringLiteral("background: rgba(128, 128, 128, 70);"));
    layout->addSpacing(4);
    layout->addWidget(sep);
    layout->addSpacing(4);

    auto* foldersBtn = new WinCommandBarButton(ChromeGlyph::Folder, tr("Folders"), WinCommandBarButton::Variant::Command, this);
    foldersBtn->setToolTip(tr("Folders"));
    m_foldersBtn = foldersBtn;
    layout->addWidget(foldersBtn);

    auto* settingsBtn = new WinCommandBarButton(ChromeGlyph::Settings, tr("Settings"), WinCommandBarButton::Variant::Command, this);
    settingsBtn->setToolTip(tr("Settings"));
    connect(settingsBtn, &QAbstractButton::clicked, this, &ModernMainTopBar::settingsClicked);
    m_settingsBtn = settingsBtn;
    layout->addWidget(settingsBtn);

    auto* newsBtn = new WinCommandBarButton(ChromeGlyph::News, tr("News"), WinCommandBarButton::Variant::Command, this);
    newsBtn->setToolTip(tr("News"));
    connect(newsBtn, &QAbstractButton::clicked, this, &ModernMainTopBar::newsClicked);
    m_newsBtn = newsBtn;
    layout->addWidget(newsBtn);

    auto* updateBtn = new WinCommandBarButton(ChromeGlyph::Update, tr("Update"), WinCommandBarButton::Variant::Command, this);
    updateBtn->setToolTip(tr("Check for updates"));
    connect(updateBtn, &QAbstractButton::clicked, this, &ModernMainTopBar::updateClicked);
    m_updateBtn = updateBtn;
    layout->addWidget(updateBtn);

    layout->addStretch(1);

    auto* catBtn = new WinCommandBarButton(ChromeGlyph::Cat, QString(), WinCommandBarButton::Variant::Command, this);
    catBtn->setCheckable(true);
    catBtn->setToolTip(tr("Toggle cat"));
    connect(catBtn, &QAbstractButton::toggled, this, &ModernMainTopBar::catToggled);
    m_catBtn = catBtn;
    layout->addWidget(catBtn);

    auto* helpBtn = new WinCommandBarButton(ChromeGlyph::Help, tr("Help"), WinCommandBarButton::Variant::Command, this);
    helpBtn->setToolTip(tr("Help"));
    m_helpBtn = helpBtn;
    layout->addWidget(helpBtn);
}

void ModernMainTopBar::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
    if (m_xamlHost) {
        return;
    }
    QPainter p(this);
    const bool isDark = isModernDarkPalette(palette());
    const QColor div = (activeModernPlatformStyle() == ModernPlatformStyle::LinuxNative)
                           ? palette().color(QPalette::Mid)
                           : (isDark ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 22));
    p.fillRect(0, height() - 1, width(), 1, div);
}

void ModernMainTopBar::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
#ifdef Q_OS_WIN
        if (m_xamlHost) {
            m_xamlHost->syncSystemTheme();
        }
#endif
        refreshLinuxIcons();
        update();
    }
}

void ModernMainTopBar::refreshLinuxIcons()
{
    if (activeModernPlatformStyle() != ModernPlatformStyle::LinuxNative || m_xamlHost) {
        return;
    }
    const QColor fg = palette().color(QPalette::WindowText);
    const QColor btnFg = palette().color(QPalette::ButtonText);
    if (m_addBtn)
        m_addBtn->setIcon(makeTintedGlyphIcon(ChromeGlyph::Add, btnFg, 16));
    if (m_newsBtn)
        m_newsBtn->setIcon(makeTintedGlyphIcon(ChromeGlyph::News, fg, 16));
    if (m_foldersBtn)
        m_foldersBtn->setIcon(makeTintedGlyphIcon(ChromeGlyph::Folder, fg, 16));
    if (m_settingsBtn)
        m_settingsBtn->setIcon(makeTintedGlyphIcon(ChromeGlyph::Settings, fg, 16));
    if (m_updateBtn)
        m_updateBtn->setIcon(makeTintedGlyphIcon(ChromeGlyph::Update, fg, 16));
    if (m_catBtn)
        m_catBtn->setIcon(makeTintedGlyphIcon(ChromeGlyph::Cat, fg, 16));
    if (m_helpBtn)
        m_helpBtn->setIcon(makeTintedGlyphIcon(ChromeGlyph::Help, fg, 16));
}

void ModernMainTopBar::setHelpMenu(QMenu* menu)
{
    m_helpMenu = menu;
    if (m_xamlHost) {
        return;
    }
    if (auto* tb = qobject_cast<QToolButton*>(m_helpBtn)) {
        tb->setMenu(menu);
    } else if (auto* wb = dynamic_cast<WinCommandBarButton*>(m_helpBtn)) {
        wb->setDropdownMenu(menu);
    }
}

void ModernMainTopBar::setFoldersMenu(QMenu* menu)
{
    m_foldersMenu = menu;
    if (m_xamlHost) {
        return;
    }
    if (auto* tb = qobject_cast<QToolButton*>(m_foldersBtn)) {
        tb->setMenu(menu);
    } else if (auto* wb = dynamic_cast<WinCommandBarButton*>(m_foldersBtn)) {
        wb->setDropdownMenu(menu);
    }
}

void ModernMainTopBar::setUpdateState(bool visible, bool enabled)
{
#ifdef Q_OS_WIN
    if (m_xamlHost) {
        m_xamlHost->setUpdateState(visible, enabled);
        return;
    }
#endif
    if (m_updateBtn) {
        m_updateBtn->setVisible(visible);
        m_updateBtn->setEnabled(enabled);
    }
}

void ModernMainTopBar::setCatState(bool visible, bool checked)
{
#ifdef Q_OS_WIN
    if (m_xamlHost) {
        m_xamlHost->setCatState(visible, checked);
        return;
    }
#endif
    if (m_catBtn) {
        m_catBtn->setVisible(visible);
        if (m_catBtn->isChecked() != checked) {
            const bool blocked = m_catBtn->blockSignals(true);
            m_catBtn->setChecked(checked);
            m_catBtn->blockSignals(blocked);
        }
        m_catBtn->update();
    }
}

void ModernMainTopBar::setNewsTooltip(const QString& text)
{
#ifdef Q_OS_WIN
    if (m_xamlHost) {
        m_xamlHost->setNewsTooltip(text);
        return;
    }
#endif
    if (m_newsBtn) {
        m_newsBtn->setToolTip(text.isEmpty() ? tr("News") : text);
    }
}

// ============================================================================
// ModernConsoleTopBar
// ============================================================================

ModernConsoleTopBar::ModernConsoleTopBar(QWidget* parent) : QWidget(parent)
{
    setFixedHeight(52);
    setAttribute(Qt::WA_TranslucentBackground);

    auto* layout = new QHBoxLayout(this);

#ifdef Q_OS_WIN
    if (isWindowsModernStyle()) {
        WinXamlIslands::ConsoleCommandBarCallbacks cb;
        cb.onLaunch = [this] { emit launchRequested(); };
        cb.onRestart = [this] { emit restartRequested(); };
        cb.onKill = [this] { emit killRequested(); };
        cb.onHelp = [this] { emit helpRequested(); };
        cb.onLaunchMenu = [this](QPoint globalPos) {
            if (m_launchMenu) {
                m_launchMenu->popup(globalPos);
            }
        };
        m_xamlHost = WinXamlIslands::createConsoleCommandBar(cb, this);
        if (m_xamlHost) {
            layout->setContentsMargins(0, 0, 0, 0);
            layout->addWidget(m_xamlHost);
            return;
        }
    }
#endif

    layout->setContentsMargins(14, 6, 14, 6);
    layout->setSpacing(8);

    auto* titleCol = new QVBoxLayout();
    titleCol->setContentsMargins(0, 0, 0, 0);
    titleCol->setSpacing(0);

    m_titleLabel = new QLabel(this);
    QFont tf = m_titleLabel->font();
    tf.setPointSizeF(13.5);
    tf.setWeight(QFont::DemiBold);
    m_titleLabel->setFont(tf);
    titleCol->addWidget(m_titleLabel);

    m_subtitleLabel = new QLabel(this);
    QFont sf = m_subtitleLabel->font();
    sf.setPointSizeF(10.5);
    m_subtitleLabel->setFont(sf);
    titleCol->addWidget(m_subtitleLabel);

    layout->addLayout(titleCol, 1);

    if (activeModernPlatformStyle() == ModernPlatformStyle::LinuxNative) {
        auto* launchBtn = new QToolButton(this);
        launchBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        launchBtn->setPopupMode(QToolButton::MenuButtonPopup);
        launchBtn->setText(tr("Launch"));
        launchBtn->setFixedHeight(32);
        launchBtn->installEventFilter(this);
        connect(launchBtn, &QToolButton::clicked, this, [this] {
            if (m_isRunning) {
                emit restartRequested();
            } else {
                emit launchRequested();
            }
        });
        m_linuxLaunchBtn = launchBtn;
        layout->addWidget(launchBtn);

        auto* killBtn = new QPushButton(tr("Kill"), this);
        killBtn->setFixedHeight(32);
        killBtn->setToolTip(tr("Kill the running instance"));
        connect(killBtn, &QAbstractButton::clicked, this, &ModernConsoleTopBar::killRequested);
        m_killBtn = killBtn;
        layout->addWidget(killBtn);

        auto* helpBtn = new QToolButton(this);
        helpBtn->setAutoRaise(true);
        helpBtn->setFixedSize(32, 32);
        helpBtn->setToolTip(tr("Help"));
        connect(helpBtn, &QAbstractButton::clicked, this, &ModernConsoleTopBar::helpRequested);
        m_helpBtn = helpBtn;
        layout->addWidget(helpBtn);
    } else {
        auto* launchBtn = new WinAccentSplitButton(this);
        launchBtn->setRunning(false);
        launchBtn->setToolTip(tr("Launch (Right-click for options)"));
        connect(launchBtn, &QAbstractButton::clicked, this, [this] {
            if (m_isRunning) {
                emit restartRequested();
            } else {
                emit launchRequested();
            }
        });
        m_launchBtn = launchBtn;
        layout->addWidget(launchBtn);

        auto* killBtn = new WinCommandBarButton(ChromeGlyph::KillHex, tr("Kill"), WinCommandBarButton::Variant::Secondary, this);
        killBtn->setToolTip(tr("Kill the running instance"));
        connect(killBtn, &QAbstractButton::clicked, this, &ModernConsoleTopBar::killRequested);
        m_killBtn = killBtn;
        layout->addWidget(killBtn);

        auto* helpBtn = new WinCommandBarButton(ChromeGlyph::Help, QString(), WinCommandBarButton::Variant::Command, this);
        helpBtn->setToolTip(tr("Help"));
        connect(helpBtn, &QAbstractButton::clicked, this, &ModernConsoleTopBar::helpRequested);
        m_helpBtn = helpBtn;
        layout->addWidget(helpBtn);
    }

    refreshColors();
}

void ModernConsoleTopBar::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
    if (m_xamlHost) {
        return;
    }
    QPainter p(this);
    const bool isDark = isModernDarkPalette(palette());
    const QColor div = (activeModernPlatformStyle() == ModernPlatformStyle::LinuxNative)
                           ? palette().color(QPalette::Mid)
                           : (isDark ? QColor(255, 255, 255, 20) : QColor(0, 0, 0, 22));
    p.fillRect(0, height() - 1, width(), 1, div);
}

void ModernConsoleTopBar::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
#ifdef Q_OS_WIN
        if (m_xamlHost) {
            m_xamlHost->syncSystemTheme();
        }
#endif
        refreshColors();
        update();
    }
}

bool ModernConsoleTopBar::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_linuxLaunchBtn && event->type() == QEvent::MouseButtonPress) {
        auto* me = static_cast<QMouseEvent*>(event);
        if (me->button() == Qt::RightButton && m_launchMenu && m_linuxLaunchBtn->isEnabled()) {
            m_launchMenu->popup(m_linuxLaunchBtn->mapToGlobal(QPoint(0, m_linuxLaunchBtn->height() + 2)));
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void ModernConsoleTopBar::refreshColors()
{
    if (m_xamlHost) {
        return;
    }
    const QColor fg = palette().color(QPalette::WindowText);
    QColor sub = fg;
    sub.setAlpha(165);

    if (m_titleLabel) {
        m_titleLabel->setStyleSheet(QStringLiteral("color: %1; background: transparent;").arg(fg.name()));
    }
    if (m_subtitleLabel) {
        m_subtitleLabel->setStyleSheet(QStringLiteral("color: %1; background: transparent;").arg(sub.name(QColor::HexArgb)));
    }
    if (activeModernPlatformStyle() == ModernPlatformStyle::LinuxNative) {
        const QColor btnFg = palette().color(QPalette::ButtonText);
        if (m_linuxLaunchBtn) {
            m_linuxLaunchBtn->setIcon(makeTintedGlyphIcon(m_isRunning ? ChromeGlyph::Restart : ChromeGlyph::Play, btnFg, 16));
        }
        if (m_killBtn) {
            m_killBtn->setIcon(makeTintedGlyphIcon(ChromeGlyph::KillHex, btnFg, 16));
        }
        if (m_helpBtn) {
            m_helpBtn->setIcon(makeTintedGlyphIcon(ChromeGlyph::Help, fg, 16));
        }
    }
}

void ModernConsoleTopBar::setLaunchMenu(QMenu* menu)
{
    m_launchMenu = menu;
    if (m_xamlHost) {
        return;
    }
    if (m_linuxLaunchBtn) {
        m_linuxLaunchBtn->setMenu(menu);
    }
    if (auto* sb = dynamic_cast<WinAccentSplitButton*>(m_launchBtn)) {
        sb->setMenu(menu);
    }
}

void ModernConsoleTopBar::updateState(const QString& instanceName, const QString& pageName, bool running, bool canLaunch, bool canRestart)
{
    m_isRunning = running;
#ifdef Q_OS_WIN
    if (m_xamlHost) {
        m_xamlHost->updateState(instanceName, pageName, running, canLaunch, canRestart);
        return;
    }
#endif
    if (m_titleLabel) {
        m_titleLabel->setText(instanceName);
    }
    if (m_subtitleLabel) {
        m_subtitleLabel->setText(pageName);
        m_subtitleLabel->setVisible(!pageName.isEmpty());
    }
    if (m_linuxLaunchBtn) {
        m_linuxLaunchBtn->setText(running ? tr("Restart") : tr("Launch"));
        m_linuxLaunchBtn->setEnabled(running ? canRestart : canLaunch);
        m_linuxLaunchBtn->setToolTip(running ? tr("Restart the running instance") : tr("Launch (Right-click for options)"));
        refreshColors();
    }
    if (auto* sb = dynamic_cast<WinAccentSplitButton*>(m_launchBtn)) {
        sb->setRunning(running);
        sb->setEnabled(running ? canRestart : canLaunch);
        sb->setToolTip(running ? tr("Restart the running instance") : tr("Launch (Right-click for options)"));
    }
    if (m_killBtn) {
        m_killBtn->setEnabled(running);
    }
}
