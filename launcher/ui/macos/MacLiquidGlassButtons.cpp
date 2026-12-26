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

#include "MacLiquidGlassButtons.h"
#include "MacLiquidGlass.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QEvent>
#include <QHeaderView>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QScrollBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QWidget>

#include "ui/MainWindow.h"

namespace {
QString cleanButtonText(QString text)
{
    text.replace(QStringLiteral("&&"), QStringLiteral("\x01"));
    text.remove(QLatin1Char('&'));
    text.replace(QStringLiteral("\x01"), QStringLiteral("&"));
    return text.trimmed();
}

bool hasExcludedAncestor(QWidget* w)
{
    for (QWidget* p = w->parentWidget(); p != nullptr; p = p->parentWidget()) {
        if (qobject_cast<QTabBar*>(p) || qobject_cast<QComboBox*>(p) || qobject_cast<QAbstractSpinBox*>(p) ||
            qobject_cast<QScrollBar*>(p) || qobject_cast<QHeaderView*>(p) || qobject_cast<QToolBar*>(p) ||
            qobject_cast<QMenuBar*>(p) || qobject_cast<QAbstractItemView*>(p)) {
            return true;
        }
    }
    return false;
}

bool isMostlyVisible(QWidget* w)
{
    if (!w || !w->isVisible()) {
        return false;
    }
    const QRect vis = w->visibleRegion().boundingRect();
    const int area = w->width() * w->height();
    const int visArea = vis.width() * vis.height();
    return area > 0 && visArea * 100 >= area * 85;
}
}  // namespace

MacLiquidGlassButtonManager* MacLiquidGlassButtonManager::instance()
{
    static MacLiquidGlassButtonManager* s_inst = new MacLiquidGlassButtonManager(qApp);
    return s_inst;
}

MacLiquidGlassButtonManager::MacLiquidGlassButtonManager(QObject* parent) : QObject(parent) {}

void MacLiquidGlassButtonManager::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;

    if (enabled) {
        qApp->installEventFilter(this);
        for (QWidget* top : QApplication::topLevelWidgets()) {
            if (top && top->isVisible() && !qobject_cast<MainWindow*>(top)) {
                scheduleSync(top);
            }
        }
    } else {
        qApp->removeEventFilter(this);
        m_pendingWindows.clear();
        for (QWidget* win : m_trackedWindows) {
            if (win) {
                MacLiquidGlass::removeWindowGlassButtons(win);
            }
        }
        m_trackedWindows.clear();
        for (QAbstractButton* btn : m_managedButtons) {
            if (btn) {
                btn->setProperty("prismGlassManaged", false);
                btn->update();
            }
        }
        m_managedButtons.clear();
        for (QTabBar* tb : m_managedTabBars) {
            if (tb) {
                tb->setProperty("prismGlassManaged", false);
                tb->update();
            }
        }
        m_managedTabBars.clear();
    }
}

bool MacLiquidGlassButtonManager::isEligibleButton(QAbstractButton* btn)
{
    if (!btn || btn->property("prismNoGlass").toBool()) {
        return false;
    }
    if (auto* pb = qobject_cast<QPushButton*>(btn)) {
        if (pb->isFlat()) {
            return false;
        }
    } else if (!btn->property("prismGlassButton").toBool()) {
        return false;
    }

    if (btn->width() < 20 || btn->height() < 18) {
        return false;
    }
    if (hasExcludedAncestor(btn)) {
        return false;
    }
    return true;
}

bool MacLiquidGlassButtonManager::eventFilter(QObject* watched, QEvent* event)
{
    if (!m_enabled) {
        return false;
    }

    if (event->type() == QEvent::Paint) {
        if (auto* btn = qobject_cast<QAbstractButton*>(watched)) {
            if (btn->property("prismGlassManaged").toBool()) {
                return true;
            }
        }
        if (auto* tb = qobject_cast<QTabBar*>(watched)) {
            if (tb->property("prismGlassManaged").toBool()) {
                return true;
            }
        }
        return false;
    }

    switch (event->type()) {
        case QEvent::Show:
        case QEvent::Hide:
        case QEvent::Resize:
        case QEvent::Move:
        case QEvent::LayoutRequest:
        case QEvent::EnabledChange:
        case QEvent::DynamicPropertyChange:
        case QEvent::Wheel: {
            if (auto* w = qobject_cast<QWidget*>(watched)) {
                QWidget* top = w->window();
                if (top && top->isWindow() && !qobject_cast<MainWindow*>(top)) {
                    scheduleSync(top);
                }
            }
            break;
        }
        case QEvent::Destroy: {
            if (auto* w = static_cast<QWidget*>(watched)) {
                m_pendingWindows.remove(w);
                m_trackedWindows.remove(w);
            }
            if (auto* b = static_cast<QAbstractButton*>(watched)) {
                m_managedButtons.remove(b);
            }
            if (auto* tb = static_cast<QTabBar*>(watched)) {
                m_managedTabBars.remove(tb);
            }
            break;
        }
        default:
            break;
    }

    return false;
}

void MacLiquidGlassButtonManager::scheduleSync(QWidget* topWindow)
{
    if (!topWindow || m_pendingWindows.contains(topWindow)) {
        return;
    }
    m_pendingWindows.insert(topWindow);
    QPointer<QWidget> safeWin(topWindow);
    QTimer::singleShot(0, this, [this, safeWin] {
        if (!safeWin) {
            return;
        }
        m_pendingWindows.remove(safeWin.data());
        if (m_enabled) {
            syncWindow(safeWin.data());
        }
    });
}

void MacLiquidGlassButtonManager::syncWindow(QWidget* topWindow)
{
    if (!topWindow || !topWindow->isVisible() || qobject_cast<MainWindow*>(topWindow)) {
        return;
    }
    if (!topWindow->testAttribute(Qt::WA_WState_Created)) {
        return;
    }

    if (!m_trackedWindows.contains(topWindow)) {
        m_trackedWindows.insert(topWindow);
        MacLiquidGlass::applyDialogGlass(topWindow, true);
    }

    QList<MacLiquidGlass::NativeButtonSpec> specs;
    const QList<QAbstractButton*> allButtons = topWindow->findChildren<QAbstractButton*>();

    for (QAbstractButton* btn : allButtons) {
        if (!btn) {
            continue;
        }

        const bool eligible = isEligibleButton(btn) && isMostlyVisible(btn);
        if (!eligible) {
            if (btn->property("prismGlassManaged").toBool()) {
                btn->setProperty("prismGlassManaged", false);
                m_managedButtons.remove(btn);
                btn->update();
            }
            continue;
        }

        if (!btn->property("prismGlassManaged").toBool()) {
            btn->setProperty("prismGlassManaged", true);
            m_managedButtons.insert(btn);
            btn->update();
        }

        MacLiquidGlass::NativeButtonSpec spec;
        spec.id = QStringLiteral("btn_%1").arg(reinterpret_cast<quintptr>(btn), 0, 16);
        spec.rect = QRect(btn->mapTo(topWindow, QPoint(0, 0)), btn->size());
        spec.title = cleanButtonText(btn->text());
        spec.toolTip = btn->toolTip();
        spec.enabled = btn->isEnabled();
        spec.visible = true;

        const QString customSym = btn->property("prismGlassSymbol").toString();
        if (!customSym.isEmpty()) {
            spec.symbolName = customSym;
        } else if (!btn->icon().isNull()) {
            spec.iconPixmap = btn->icon().pixmap(16, 16);
        }

        if (btn->property("prismGlassCircle").toBool()) {
            spec.kind = MacLiquidGlass::NativeButtonKind::GlassCircle;
            spec.glyphColor = QColor(242, 242, 247);
        } else if (btn->property("prismGlassProminent").toBool() ||
                   (qobject_cast<QPushButton*>(btn) && static_cast<QPushButton*>(btn)->isDefault())) {
            spec.kind = MacLiquidGlass::NativeButtonKind::ProminentGlass;
            spec.tint = QColor(146, 227, 88, 255);
            spec.glyphColor = QColor(20, 24, 16);
        } else {
            spec.kind = MacLiquidGlass::NativeButtonKind::StandardGlass;
            spec.glyphColor = QColor(242, 242, 247);
        }

        QMenu* btnMenu = nullptr;
        if (auto* pb = qobject_cast<QPushButton*>(btn)) {
            btnMenu = pb->menu();
        } else if (auto* tb = qobject_cast<QToolButton*>(btn)) {
            btnMenu = tb->menu();
        }

        if (btnMenu) {
            spec.popupMenu = btnMenu;
        } else {
            QPointer<QAbstractButton> safeBtn(btn);
            spec.onClick = [safeBtn] {
                if (safeBtn && safeBtn->isEnabled()) {
                    safeBtn->click();
                }
            };
        }

        specs.append(spec);
    }

    QList<MacLiquidGlass::NativeSegmentedSpec> segSpecs;
    const QList<QTabWidget*> tabWidgets = topWindow->findChildren<QTabWidget*>();
    for (QTabWidget* tw : tabWidgets) {
        if (!tw || tw->count() < 2) {
            continue;
        }
        QTabBar* tb = tw->tabBar();
        if (!tb || !tw->isVisible() || !isMostlyVisible(tb)) {
            if (tb && tb->property("prismGlassManaged").toBool()) {
                tb->setProperty("prismGlassManaged", false);
                m_managedTabBars.remove(tb);
                tb->update();
            }
            continue;
        }

        if (!tb->property("prismGlassManaged").toBool()) {
            tb->setProperty("prismGlassManaged", true);
            m_managedTabBars.insert(tb);
            tb->update();
        }

        QPointer<QWidget> safeWin(topWindow);
        connect(tw, &QTabWidget::currentChanged, this, [this, safeWin](int) {
            if (safeWin && m_enabled) {
                scheduleSync(safeWin.data());
            }
        }, Qt::UniqueConnection);

        MacLiquidGlass::NativeSegmentedSpec seg;
        seg.id = QStringLiteral("tab_%1").arg(reinterpret_cast<quintptr>(tw), 0, 16);
        const int barY = tb->mapTo(topWindow, QPoint(0, 0)).y();
        const int leftX = tw->mapTo(topWindow, QPoint(0, 0)).x();
        seg.rect = QRect(leftX, barY, tw->width(), std::max(tb->height(), 28));
        seg.selectedIndex = tw->currentIndex();
        seg.visible = true;
        for (int i = 0; i < tw->count(); ++i) {
            seg.labels.append(cleanButtonText(tw->tabText(i)));
            seg.enabledSegments.append(tw->isTabEnabled(i));
        }
        QPointer<QTabWidget> safeTw(tw);
        seg.onSelect = [safeTw](int idx) {
            if (safeTw && idx >= 0 && idx < safeTw->count()) {
                safeTw->setCurrentIndex(idx);
            }
        };
        segSpecs.append(seg);
    }

    MacLiquidGlass::updateWindowGlassControls(topWindow, specs, segSpecs);
}
