/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <QEvent>
#include <QListView>
#include <QPainter>
#include <QScrollBar>
#include <QStyledItemDelegate>

#include "Application.h"
#include "ui/modern/ModernChromeWidgets.h"
#include "ui/themes/ThemeManager.h"

class BasePage;
const int pageIconSize = 24;

class PageViewDelegate : public QStyledItemDelegate {
   public:
    PageViewDelegate(QObject* parent) : QStyledItemDelegate(parent) {}
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        if (APPLICATION->themeManager()->isLiquidGlassActive()) {
            size.setHeight(qMax(size.height(), 34));
        } else {
            size.setHeight(qMax(size.height(), 32));
        }
        return size;
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        if (!APPLICATION->themeManager()->isLiquidGlassActive()) {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }

        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        const ModernPlatformStyle style = activeModernPlatformStyle();
        const bool selected = (opt.state & QStyle::State_Selected);
        const bool hovered = (opt.state & QStyle::State_MouseOver);

        if (style == ModernPlatformStyle::MacOS) {
            const QRectF pillRect = QRectF(opt.rect).adjusted(10, 2, -10, -2);
            if (selected) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(QColor(255, 255, 255, 36));
                painter->drawRoundedRect(pillRect, 8.0, 8.0);
            } else if (hovered) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(QColor(255, 255, 255, 16));
                painter->drawRoundedRect(pillRect, 8.0, 8.0);
            }

            const int iconSize = 20;
            const QRect iconRect(int(pillRect.left()) + 10, int(pillRect.center().y()) - iconSize / 2, iconSize, iconSize);
            opt.icon.paint(painter, iconRect, Qt::AlignCenter);

            QFont f = opt.font;
            f.setPointSizeF(13.0);
            f.setWeight(selected ? QFont::DemiBold : QFont::Normal);
            painter->setFont(f);
            painter->setPen(selected ? QColor(255, 255, 255) : QColor(225, 225, 230));

            const QRect textRect(iconRect.right() + 9, int(pillRect.top()), int(pillRect.right()) - iconRect.right() - 16,
                                 int(pillRect.height()));
            const QString elided = painter->fontMetrics().elidedText(opt.text, Qt::ElideRight, textRect.width());
            painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, elided);

            painter->restore();
            return;
        }

        const bool isDark = isModernDarkPalette(opt.palette);
        const QColor fg = opt.palette.color(QPalette::WindowText);
        const QColor accent = isDark ? QColor(146, 227, 88) : QColor(63, 140, 24);
        const QRectF rowRect = (style == ModernPlatformStyle::Windows10)
                                   ? QRectF(opt.rect).adjusted(0, 1, 0, -1)
                                   : QRectF(opt.rect).adjusted(8, 2, -8, -2);

        if (style == ModernPlatformStyle::Windows11) {
            if (selected) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(isDark ? QColor(255, 255, 255, 18) : QColor(0, 0, 0, 14));
                painter->drawRoundedRect(rowRect, 4.0, 4.0);
                painter->setBrush(accent);
                painter->drawRoundedRect(QRectF(rowRect.left(), rowRect.center().y() - 8.0, 3.0, 16.0), 1.5, 1.5);
            } else if (hovered) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(isDark ? QColor(255, 255, 255, 12) : QColor(0, 0, 0, 9));
                painter->drawRoundedRect(rowRect, 4.0, 4.0);
            }
        } else if (style == ModernPlatformStyle::Windows10) {
            if (selected) {
                painter->setPen(Qt::NoPen);
                painter->setBrush(isDark ? QColor(255, 255, 255, 22) : QColor(0, 0, 0, 16));
                painter->drawRect(rowRect);
                painter->setBrush(accent);
                painter->drawRect(QRectF(rowRect.left(), rowRect.center().y() - 11.0, 3.0, 22.0));
            } else if (hovered) {
                painter->setPen(QPen(isDark ? QColor(255, 255, 255, 55) : QColor(0, 0, 0, 45), 1.0));
                painter->setBrush(isDark ? QColor(255, 255, 255, 14) : QColor(0, 0, 0, 10));
                painter->drawRect(rowRect.adjusted(0.5, 0.5, -0.5, -0.5));
            }
        } else {
            // LinuxNative (Adwaita / Breeze style highlight)
            if (selected) {
                QColor sel = opt.palette.color(QPalette::Highlight);
                sel.setAlpha(isDark ? 55 : 38);
                painter->setPen(Qt::NoPen);
                painter->setBrush(sel);
                painter->drawRoundedRect(rowRect, 6.0, 6.0);
            } else if (hovered) {
                QColor hov = fg;
                hov.setAlpha(18);
                painter->setPen(Qt::NoPen);
                painter->setBrush(hov);
                painter->drawRoundedRect(rowRect, 6.0, 6.0);
            }
        }

        const int iconSize = 20;
        const QRect iconRect(int(rowRect.left()) + 12, int(rowRect.center().y()) - iconSize / 2, iconSize, iconSize);
        opt.icon.paint(painter, iconRect, Qt::AlignCenter);

        QFont f = opt.font;
        f.setPointSizeF(12.5);
        f.setWeight(selected ? QFont::DemiBold : QFont::Normal);
        painter->setFont(f);
        QColor textCol = fg;
        if (!selected) {
            textCol.setAlpha(215);
        }
        painter->setPen(textCol);

        const QRect textRect(iconRect.right() + 10, int(rowRect.top()), int(rowRect.right()) - iconRect.right() - 16,
                             int(rowRect.height()));
        const QString elided = painter->fontMetrics().elidedText(opt.text, Qt::ElideRight, textRect.width());
        painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, elided);

        painter->restore();
    }
};

class PageModel : public QAbstractListModel {
   public:
    PageModel(QObject* parent = 0) : QAbstractListModel(parent)
    {
        QPixmap empty(pageIconSize, pageIconSize);
        empty.fill(Qt::transparent);
        m_emptyIcon = QIcon(empty);
    }
    virtual ~PageModel() {}

    int rowCount(const QModelIndex& parent = QModelIndex()) const { return parent.isValid() ? 0 : m_pages.size(); }
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const
    {
        switch (role) {
            case Qt::DisplayRole:
                return m_pages.at(index.row())->displayName();
            case Qt::DecorationRole: {
                QIcon icon = m_pages.at(index.row())->icon();
                if (icon.isNull())
                    icon = m_emptyIcon;
                // HACK: fixes icon stretching on windows. TODO: report Qt bug for this
                return QIcon(icon.pixmap(QSize(48, 48)));
            }
        }
        return QVariant();
    }

    void setPages(const QList<BasePage*>& pages)
    {
        beginResetModel();
        m_pages = pages;
        endResetModel();
    }
    const QList<BasePage*>& pages() const { return m_pages; }

    BasePage* findPageEntryById(QString id)
    {
        for (auto page : m_pages) {
            if (page->id() == id)
                return page;
        }
        return nullptr;
    }

    QList<BasePage*> m_pages;
    QIcon m_emptyIcon;
};

class PageView : public QListView {
   public:
    PageView(QWidget* parent = 0) : QListView(parent)
    {
        setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Expanding);
        setItemDelegate(new PageViewDelegate(this));
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }

    virtual QSize sizeHint() const
    {
        int width = sizeHintForColumn(0) + frameWidth() * 2 + 5;
        if (verticalScrollBar()->isVisible())
            width += verticalScrollBar()->width();
        return QSize(width, 100);
    }

    virtual bool eventFilter(QObject* obj, QEvent* event)
    {
        if (obj == verticalScrollBar() && (event->type() == QEvent::Show || event->type() == QEvent::Hide))
            updateGeometry();
        return QListView::eventFilter(obj, event);
    }
};
