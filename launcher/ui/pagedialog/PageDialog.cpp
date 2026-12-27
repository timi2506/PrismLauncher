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

#include "PageDialog.h"

#include <QDialogButtonBox>
#include <QKeyEvent>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

#include "Application.h"
#include "settings/SettingsObject.h"

#include "ui/modern/ModernChromeWidgets.h"
#include "ui/themes/ThemeManager.h"
#include "ui/widgets/PageContainer.h"
#ifdef Q_OS_MACOS
#include "ui/macos/MacLiquidGlass.h"
#endif
#ifdef Q_OS_WIN
#include "ui/win/WinFluent.h"
#endif

PageDialog::PageDialog(BasePageProvider* pageProvider, QString defaultId, QWidget* parent) : QDialog(parent)
{
    setWindowTitle(pageProvider->dialogTitle());
    m_container = new PageContainer(pageProvider, std::move(defaultId), this);

    auto* mainLayout = new QVBoxLayout(this);

    auto* focusStealer = new QPushButton(this);
    mainLayout->addWidget(focusStealer);
    focusStealer->setDefault(true);
    focusStealer->hide();

    mainLayout->addWidget(m_container);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    setLayout(mainLayout);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Help | QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("&OK"));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("&Cancel"));
    buttons->button(QDialogButtonBox::Help)->setText(tr("Help"));
    buttons->setContentsMargins(0, 0, 6, 6);
    m_container->addButtons(buttons);

    connect(buttons->button(QDialogButtonBox::Ok), &QPushButton::clicked, this, &PageDialog::accept);
    connect(buttons->button(QDialogButtonBox::Cancel), &QPushButton::clicked, this, &PageDialog::reject);
    connect(buttons->button(QDialogButtonBox::Help), &QPushButton::clicked, m_container, &PageContainer::help);

    restoreGeometry(QByteArray::fromBase64(APPLICATION->settings()->get("PagedGeometry").toString().toUtf8()));

    applyLiquidGlassChrome(APPLICATION->themeManager()->isLiquidGlassActive());
}

void PageDialog::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::StyleChange && m_container) {
        applyLiquidGlassChrome(APPLICATION->themeManager()->isLiquidGlassActive());
    }
    QDialog::changeEvent(event);
}

void PageDialog::showEvent(QShowEvent* event)
{
    QDialog::showEvent(event);
    if (APPLICATION->themeManager()->isLiquidGlassActive()) {
        applyLiquidGlassChrome(true);
    }
}

void PageDialog::resizeEvent(QResizeEvent* event)
{
    QDialog::resizeEvent(event);
#ifdef Q_OS_MACOS
    if (APPLICATION->themeManager()->isLiquidGlassActive() && activeModernPlatformStyle() == ModernPlatformStyle::MacOS && m_container) {
        MacLiquidGlass::updateSidebarWindowWidth(this, m_container->sidebarWidth());
    }
#endif
}

void PageDialog::paintEvent(QPaintEvent* event)
{
    if (!APPLICATION->themeManager()->isLiquidGlassActive()) {
        QDialog::paintEvent(event);
        return;
    }

    const ModernPlatformStyle style = activeModernPlatformStyle();
    bool mica = false;
#ifdef Q_OS_WIN
    mica = WinFluent::isMicaActive(this);
#endif
    if (style == ModernPlatformStyle::MacOS && !mica) {
        QDialog::paintEvent(event);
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

        const QRectF cardRect(sideW + 4.0, 6.0, std::max(0, width() - sideW - 12), std::max(0, height() - 14));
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

void PageDialog::applyLiquidGlassChrome(bool enabled)
{
    if (!m_container) {
        return;
    }
    const bool useMacNativeChrome = (activeModernPlatformStyle() == ModernPlatformStyle::MacOS);
    if (enabled) {
        m_container->applyLiquidGlassStyle(true, false, 10, useMacNativeChrome ? 42 : 12);
        if (useMacNativeChrome) {
#ifdef Q_OS_MACOS
            setAttribute(Qt::WA_TranslucentBackground, true);
            m_container->setAttribute(Qt::WA_TranslucentBackground, true);
            MacLiquidGlass::applySidebarWindowGlass(this, m_container->sidebarWidth(), true);
#endif
        } else {
#ifdef Q_OS_MACOS
            MacLiquidGlass::removeSidebarWindowGlass(this);
#endif
            m_container->setAttribute(Qt::WA_TranslucentBackground, true);
#ifdef Q_OS_WIN
            WinFluent::applyWindowMica(this, true);
#else
            setAttribute(Qt::WA_TranslucentBackground, false);
#endif
        }
    } else {
#ifdef Q_OS_MACOS
        MacLiquidGlass::removeSidebarWindowGlass(this);
#endif
#ifdef Q_OS_WIN
        WinFluent::removeWindowMica(this);
#endif
        setAttribute(Qt::WA_TranslucentBackground, false);
        m_container->setAttribute(Qt::WA_TranslucentBackground, false);
        m_container->applyLiquidGlassStyle(false);
    }
    update();
}

void PageDialog::accept()
{
    if (handleClose())
        QDialog::accept();
}

void PageDialog::closeEvent(QCloseEvent* event)
{
    if (handleClose())
        QDialog::closeEvent(event);
}

bool PageDialog::handleClose()
{
    qDebug() << "Paged dialog close requested";
    if (!m_container->prepareToClose())
        return false;

    qDebug() << "Paged dialog close approved";
    APPLICATION->settings()->set("PagedGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    qDebug() << "Paged dialog geometry saved";

    emit applied();
    return true;
}
