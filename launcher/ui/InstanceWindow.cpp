// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (C) 2023 TheKodeToad <TheKodeToad@proton.me>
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
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "InstanceWindow.h"
#include "Application.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QTimer>

#include "ui/widgets/PageContainer.h"

#include "InstancePageProvider.h"

#include "icons/IconList.h"
#include "ui/modern/ModernChromeWidgets.h"
#include "ui/themes/ThemeManager.h"
#ifdef Q_OS_MACOS
#include "ui/macos/MacLiquidGlass.h"
#endif
#ifdef Q_OS_WIN
#include "ui/win/WinFluent.h"
#endif
#include <QPainter>

InstanceWindow::InstanceWindow(MinecraftInstance* instance, QWidget* parent) : QMainWindow(parent), m_instance(instance)
{
    setAttribute(Qt::WA_DeleteOnClose);

    auto icon = APPLICATION->icons()->getIcon(m_instance->iconKey());
    QString windowTitle = tr("Console window for ") + m_instance->name();

    // Set window properties
    {
        setWindowIcon(icon);
        setWindowTitle(windowTitle);
    }

    // Add page container
    {
        auto provider = std::make_shared<InstancePageProvider>(m_instance);
        m_container = new PageContainer(provider.get(), "console", this);
        m_container->setParentContainer(this);
        m_container->setSaveOnPageChange(true);
        setCentralWidget(m_container);
        setContentsMargins(0, 0, 0, 0);
    }

    // Add custom buttons to the page container layout.
    {
        m_bottomButtonsWidget = new QWidget(this);
        auto horizontalLayout = new QHBoxLayout(m_bottomButtonsWidget);
        horizontalLayout->setObjectName(QStringLiteral("horizontalLayout"));
        horizontalLayout->setContentsMargins(0, 0, 6, 6);

        auto btnHelp = new QPushButton(this);
        btnHelp->setText(tr("Help"));
        horizontalLayout->addWidget(btnHelp);
        connect(btnHelp, &QPushButton::clicked, m_container, &PageContainer::help);

        auto spacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);
        horizontalLayout->addSpacerItem(spacer);

        m_launchButton = new QToolButton(this);
        m_launchButton->setText(tr("&Launch"));
        m_launchButton->setToolTip(tr("Launch the instance"));
        m_launchButton->setPopupMode(QToolButton::MenuButtonPopup);
        m_launchButton->setMinimumWidth(80);  // HACK!!
        horizontalLayout->addWidget(m_launchButton);
        connect(m_launchButton, &QPushButton::clicked, this, [this] { APPLICATION->launch(m_instance); });

        m_glassLaunchButton = new QPushButton(this);
        m_glassLaunchButton->setText(tr("Launch"));
        m_glassLaunchButton->setToolTip(tr("Launch the instance"));
        m_glassLaunchButton->setProperty("prismGlassProminent", true);
        m_glassLaunchButton->setMinimumWidth(84);
        horizontalLayout->addWidget(m_glassLaunchButton);
        connect(m_glassLaunchButton, &QPushButton::clicked, this, [this] { APPLICATION->launch(m_instance); });

        m_glassLaunchMenuButton = new QPushButton(this);
        m_glassLaunchMenuButton->setToolTip(tr("Launch options"));
        m_glassLaunchMenuButton->setFixedSize(32, 32);
        m_glassLaunchMenuButton->setProperty("prismGlassCircle", true);
        m_glassLaunchMenuButton->setProperty("prismGlassSymbol", QStringLiteral("ellipsis"));
        horizontalLayout->addWidget(m_glassLaunchMenuButton);

        m_restartButton = new QPushButton(this);
        m_restartButton->setText(tr("&Restart"));
        m_restartButton->setToolTip(tr("Restart the running instance"));
        horizontalLayout->addWidget(m_restartButton);
        connect(m_restartButton, &QPushButton::clicked, this, &InstanceWindow::restartInstance);

        m_restartButton->hide();

        m_killButton = new QPushButton(this);
        m_killButton->setText(tr("&Kill"));
        m_killButton->setToolTip(tr("Kill the running instance"));
        m_killButton->setShortcut(QKeySequence(tr("Ctrl+K")));
        horizontalLayout->addWidget(m_killButton);
        connect(m_killButton, &QPushButton::clicked, this, [this] { APPLICATION->kill(m_instance); });

        updateButtons();

        m_closeButton = new QPushButton(this);
        m_closeButton->setText(tr("Close"));
        horizontalLayout->addWidget(m_closeButton);
        connect(m_closeButton, &QPushButton::clicked, this, &QMainWindow::close);

        m_container->addButtons(m_bottomButtonsWidget);

        connect(m_instance, &BaseInstance::profilerChanged, this, &InstanceWindow::updateButtons);
        connect(APPLICATION, &Application::globalSettingsApplied, this, &InstanceWindow::updateButtons);
    }

    // restore window state
    {
        auto base64State = APPLICATION->settings()->get("ConsoleWindowState").toString().toUtf8();
        restoreState(QByteArray::fromBase64(base64State));
        auto base64Geometry = APPLICATION->settings()->get("ConsoleWindowGeometry").toString().toUtf8();
        restoreGeometry(QByteArray::fromBase64(base64Geometry));
    }

    // set up instance and launch process recognition
    {
        auto launchTask = m_instance->getLaunchTask();
        instanceLaunchTaskChanged(launchTask);
        connect(m_instance, &BaseInstance::launchTaskChanged, this, &InstanceWindow::instanceLaunchTaskChanged);
        connect(m_instance, &BaseInstance::runningStatusChanged, this, &InstanceWindow::runningStateChanged);
    }

    // set up instance destruction detection
    {
        connect(m_instance, &BaseInstance::statusChanged, this, &InstanceWindow::on_instanceStatusChanged);
    }

    // add ourself as the modpack page's instance window
    {
        static_cast<ManagedPackPage*>(m_container->getPage("managed_pack"))->setInstanceWindow(this);
    }

    connect(m_container, &PageContainer::selectedPageChanged, this, [this](BasePage*, BasePage* current) {
        syncLiquidGlassToolbar(current);
    });
    applyLiquidGlassChrome(APPLICATION->themeManager()->isLiquidGlassActive());

    show();
}

void InstanceWindow::on_instanceStatusChanged(BaseInstance::Status, BaseInstance::Status newStatus)
{
    if (newStatus == BaseInstance::Status::Gone) {
        m_doNotSave = true;
        close();
    }
}

void InstanceWindow::updateButtons()
{
    const bool running = m_instance->isRunning();
    const bool liquidGlass = APPLICATION->themeManager()->isLiquidGlassActive();
    m_launchButton->setVisible(!liquidGlass && !running);
    m_glassLaunchButton->setVisible(liquidGlass && !running);
    m_glassLaunchMenuButton->setVisible(liquidGlass && !running);
    m_glassLaunchButton->setEnabled(m_instance->canLaunch());
    m_glassLaunchMenuButton->setEnabled(m_instance->canLaunch());
    m_restartButton->setVisible(running);

    m_launchButton->setEnabled(m_instance->canLaunch());
    m_restartButton->setEnabled(running && !m_restartQueued);
    m_killButton->setEnabled(running);

    QMenu* launchMenu = m_launchButton->menu();
    if (launchMenu)
        launchMenu->clear();
    else
        launchMenu = new QMenu(this);
    m_instance->populateLaunchMenu(launchMenu);
    m_launchButton->setMenu(launchMenu);
    m_glassLaunchMenuButton->setMenu(launchMenu);
    syncLiquidGlassToolbar();
}

void InstanceWindow::instanceLaunchTaskChanged(LaunchTask* proc)
{
    m_proc = proc;
}

void InstanceWindow::runningStateChanged(bool running)
{
    updateButtons();
    m_container->refreshContainer();
    if (running) {
        selectPage("log");
    } else if (m_restartQueued) {
        m_restartQueued = false;
        // Wait until the current launch controller has handled the stopped instance before launching again.
        QTimer::singleShot(0, this, [this] {
            APPLICATION->launch(m_instance);
            updateButtons();
        });
    }
}

void InstanceWindow::restartInstance()
{
    if (!m_instance->isRunning()) {
        return;
    }

    m_restartQueued = APPLICATION->kill(m_instance);
    updateButtons();
}

bool InstanceWindow::event(QEvent* event)
{
    if (event->type() == QEvent::WindowDeactivate && !m_ignoreDeactivate) {
        m_container->selectedPage()->apply();
    }
    if (event->type() == QEvent::Show) {
        if (APPLICATION->themeManager()->isLiquidGlassActive()) {
            applyLiquidGlassChrome(true);
        }
    } else if (event->type() == QEvent::StyleChange && m_glassLaunchButton) {
        applyLiquidGlassChrome(APPLICATION->themeManager()->isLiquidGlassActive());
        updateButtons();
    }
    return QMainWindow::event(event);
}

void InstanceWindow::paintEvent(QPaintEvent* event)
{
    if (!m_liquidGlassChrome) {
        QMainWindow::paintEvent(event);
        return;
    }

    const ModernPlatformStyle style = activeModernPlatformStyle();
    bool mica = false;
#ifdef Q_OS_WIN
    mica = WinFluent::isMicaActive(this);
#endif
    if (style == ModernPlatformStyle::MacOS && !mica) {
        QMainWindow::paintEvent(event);
        return;
    }

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const int sideW = m_container ? m_container->sidebarWidth() : 190;
    const bool isDark = isModernDarkPalette(palette());

    if (style == ModernPlatformStyle::Windows11) {
        if (mica) {
            p.setCompositionMode(QPainter::CompositionMode_Source);
            p.fillRect(rect(), Qt::transparent);
            p.setCompositionMode(QPainter::CompositionMode_SourceOver);
        } else {
            p.fillRect(rect(), isDark ? QColor(32, 32, 32) : QColor(243, 243, 243));
        }

        const int topH = (m_modernConsoleBar && m_modernConsoleBar->isVisible()) ? m_modernConsoleBar->height() : 0;
        const QRectF cardRect(sideW + 4.0, topH + 4.0, std::max(0, width() - sideW - 12), std::max(0, height() - topH - 12));
        if (cardRect.width() > 20 && cardRect.height() > 20) {
            const QColor cardBg = isDark ? QColor(44, 44, 48, mica ? 175 : 255) : QColor(255, 255, 255, mica ? 205 : 255);
            const QColor cardBorder = isDark ? QColor(255, 255, 255, 18) : QColor(0, 0, 0, 16);
            p.setPen(QPen(cardBorder, 1.0));
            p.setBrush(cardBg);
            p.drawRoundedRect(cardRect, 8.0, 8.0);
        }
        return;
    }

    if (style == ModernPlatformStyle::Windows10) {
        const QColor sideBg = isDark ? QColor(31, 31, 31) : QColor(230, 230, 230);
        const QColor contentBg = isDark ? QColor(43, 43, 43) : QColor(255, 255, 255);
        const QColor div = isDark ? QColor(56, 56, 56) : QColor(205, 205, 205);
        p.fillRect(0, 0, sideW, height(), sideBg);
        p.fillRect(sideW, 0, width() - sideW, height(), contentBg);
        p.fillRect(sideW, 0, 1, height(), div);
        return;
    }

    const QColor sideBg = palette().color(QPalette::Window);
    const QColor contentBg = palette().color(QPalette::Base);
    const QColor div = palette().color(QPalette::Mid);
    p.fillRect(0, 0, sideW, height(), sideBg);
    p.fillRect(sideW, 0, width() - sideW, height(), contentBg);
    p.fillRect(sideW, 0, 1, height(), div);
}

void InstanceWindow::applyLiquidGlassChrome(bool enabled)
{
    m_liquidGlassChrome = enabled;
    const bool useMacNativeChrome = (activeModernPlatformStyle() == ModernPlatformStyle::MacOS);
    if (enabled) {
        if (m_bottomButtonsWidget) {
            m_bottomButtonsWidget->hide();
        }
        if (useMacNativeChrome) {
            if (m_modernConsoleBar) {
                m_modernConsoleBar->hide();
            }
            m_container->applyLiquidGlassStyle(true, true, 4, 6);
#ifdef Q_OS_MACOS
            setAttribute(Qt::WA_TranslucentBackground, true);
            m_container->setAttribute(Qt::WA_TranslucentBackground, true);

            MacLiquidGlass::applySidebarWindowGlass(this, m_container->sidebarWidth(), true);

            MacLiquidGlass::ConsoleToolbarCallbacks cb;
            cb.onHelp = [this] { m_container->help(); };
            cb.onLaunch = [this] { APPLICATION->launch(m_instance); };
            cb.onRestart = [this] { restartInstance(); };
            cb.onKill = [this] { APPLICATION->kill(m_instance); };
            cb.launchMenu = m_launchButton ? m_launchButton->menu() : nullptr;
            MacLiquidGlass::configureConsoleWindowToolbar(this, cb);
#endif
        } else {
#ifdef Q_OS_MACOS
            MacLiquidGlass::removeSidebarWindowGlass(this);
#endif
            if (!m_modernConsoleBar) {
                m_modernConsoleBar = new ModernConsoleTopBar(m_container);
                connect(m_modernConsoleBar, &ModernConsoleTopBar::helpRequested, m_container, &PageContainer::help);
                connect(m_modernConsoleBar, &ModernConsoleTopBar::launchRequested, this, [this] { APPLICATION->launch(m_instance); });
                connect(m_modernConsoleBar, &ModernConsoleTopBar::restartRequested, this, &InstanceWindow::restartInstance);
                connect(m_modernConsoleBar, &ModernConsoleTopBar::killRequested, this, [this] { APPLICATION->kill(m_instance); });
                m_container->setTopBarWidget(m_modernConsoleBar);
            }
            m_modernConsoleBar->setLaunchMenu(m_launchButton ? m_launchButton->menu() : nullptr);
            m_modernConsoleBar->show();
            m_container->applyLiquidGlassStyle(true, true, 4, 8);
            m_container->setAttribute(Qt::WA_TranslucentBackground, true);
#ifdef Q_OS_WIN
            WinFluent::applyWindowMica(this, true);
#else
            setAttribute(Qt::WA_TranslucentBackground, false);
#endif
        }
        syncLiquidGlassToolbar();
    } else {
#ifdef Q_OS_MACOS
        MacLiquidGlass::removeSidebarWindowGlass(this);
#endif
#ifdef Q_OS_WIN
        WinFluent::removeWindowMica(this);
#endif
        if (m_modernConsoleBar) {
            m_modernConsoleBar->hide();
        }
        setAttribute(Qt::WA_TranslucentBackground, false);
        m_container->setAttribute(Qt::WA_TranslucentBackground, false);
        m_container->applyLiquidGlassStyle(false);
        if (m_bottomButtonsWidget) {
            m_bottomButtonsWidget->show();
        }
    }
    update();
}

void InstanceWindow::syncLiquidGlassToolbar(BasePage* pageOverride)
{
    if (!m_liquidGlassChrome || !m_instance) {
        return;
    }
    const bool running = m_instance->isRunning();
    BasePage* activePage = pageOverride ? pageOverride : (m_container ? m_container->selectedPage() : nullptr);
    const QString pageName = activePage ? activePage->displayName() : QString();
    if (m_modernConsoleBar && activeModernPlatformStyle() != ModernPlatformStyle::MacOS) {
        m_modernConsoleBar->setLaunchMenu(m_launchButton ? m_launchButton->menu() : nullptr);
        m_modernConsoleBar->updateState(m_instance->name(), pageName, running, m_instance->canLaunch(), running && !m_restartQueued);
    }
#ifdef Q_OS_MACOS
    if (activeModernPlatformStyle() == ModernPlatformStyle::MacOS) {
        MacLiquidGlass::updateConsoleToolbarState(
            this, m_instance->name(), pageName, running, m_instance->canLaunch(), running && !m_restartQueued);
    }
#endif
}

void InstanceWindow::closeEvent(QCloseEvent* event)
{
    bool proceed = true;
    if (!m_doNotSave) {
        proceed &= m_container->prepareToClose();
    }

    if (!proceed) {
        return;
    }

    APPLICATION->settings()->set("ConsoleWindowState", QString::fromUtf8(saveState().toBase64()));
    APPLICATION->settings()->set("ConsoleWindowGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    emit isClosing();
    // HACK: avoid double apply, since closing also causes a deactivate
    m_ignoreDeactivate = true;
    event->accept();
}

bool InstanceWindow::saveAll()
{
    return m_container->saveAll();
}

QString InstanceWindow::instanceId()
{
    return m_instance->id();
}

bool InstanceWindow::selectPage(QString pageId)
{
    return m_container->selectPage(pageId);
}

void InstanceWindow::refreshContainer()
{
    m_container->refreshContainer();
}

BasePage* InstanceWindow::selectedPage() const
{
    return m_container->selectedPage();
}

bool InstanceWindow::requestClose()
{
    if (m_container->prepareToClose()) {
        close();
        return true;
    }
    return false;
}
