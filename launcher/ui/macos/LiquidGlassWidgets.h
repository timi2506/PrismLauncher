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

#include <QAbstractButton>
#include <QIcon>
#include <QList>
#include <QPixmap>
#include <QString>
#include <QWidget>

#ifdef Q_OS_MACOS
#include "ui/macos/MacLiquidGlass.h"
#endif

class QLabel;
class QMenu;
class QHBoxLayout;
class BaseInstance;

enum class LiquidGlassGlyph {
    News,
    Help,
    Folder,
    Settings,
    Update,
    Cat,
    AddHex,
    MoreDots,
    Play,
    Stop,
    KillHex,
    EditHex,
    Export,
    DuplicateHex,
    Shortcut,
    DeleteTrash,
};

class LiquidGlassIconButton : public QAbstractButton {
    Q_OBJECT

   public:
    enum class ButtonStyle {
        GlassCircle,
        GlassDropdown,
        GlassSegment,
        AccentCircle,
        GridAction,
    };

    explicit LiquidGlassIconButton(LiquidGlassGlyph glyph, ButtonStyle style, QWidget* parent = nullptr);

    void setGlyph(LiquidGlassGlyph glyph);
    void setAccentColor(const QColor& color);
    void setGlyphColor(const QColor& color);
    void setMenu(QMenu* menu);
    QMenu* menu() const { return m_menu; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

   protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent* event) override;
#else
    void enterEvent(QEvent* event) override;
#endif
    void leaveEvent(QEvent* event) override;

   private:
    LiquidGlassGlyph m_glyph;
    ButtonStyle m_style;
    QColor m_accentColor{ 146, 227, 88 };
    QColor m_glyphColor{ 242, 242, 247 };
    QMenu* m_menu = nullptr;
    bool m_hovered = false;
};

class LiquidGlassTopBar : public QWidget {
    Q_OBJECT

   public:
    explicit LiquidGlassTopBar(QWidget* parent = nullptr);

    LiquidGlassIconButton* newsButton() const { return m_newsBtn; }
    LiquidGlassIconButton* helpButton() const { return m_helpBtn; }
    LiquidGlassIconButton* foldersButton() const { return m_foldersBtn; }
    LiquidGlassIconButton* settingsButton() const { return m_settingsBtn; }
    LiquidGlassIconButton* updateButton() const { return m_updateBtn; }
    LiquidGlassIconButton* catButton() const { return m_catBtn; }
    LiquidGlassIconButton* addButton() const { return m_addBtn; }

    void setUpdateVisible(bool visible);
    void setCatVisible(bool visible);
    void setCatChecked(bool checked);
    void setNewsTooltip(const QString& text);

   protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

   private:
    void updateUtilityCapsuleLayout();

    LiquidGlassIconButton* m_newsBtn = nullptr;
    LiquidGlassIconButton* m_helpBtn = nullptr;
    LiquidGlassIconButton* m_foldersBtn = nullptr;
    QWidget* m_utilityCapsule = nullptr;
    QHBoxLayout* m_utilityLayout = nullptr;
    LiquidGlassIconButton* m_settingsBtn = nullptr;
    LiquidGlassIconButton* m_updateBtn = nullptr;
    LiquidGlassIconButton* m_catBtn = nullptr;
    LiquidGlassIconButton* m_addBtn = nullptr;
};

class LiquidGlassAccountWidget : public QWidget {
    Q_OBJECT

   public:
    explicit LiquidGlassAccountWidget(QWidget* parent = nullptr);

    void setAccount(const QString& displayName, const QPixmap& avatar);
    void setMenu(QMenu* menu);

#ifdef Q_OS_MACOS
    MacLiquidGlass::NativeButtonSpec nativeButtonSpec(QWidget* rootWindow) const;
#endif
    QSize sizeHint() const override;

   protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent* event) override;
#else
    void enterEvent(QEvent* event) override;
#endif
    void leaveEvent(QEvent* event) override;

   private:
    QRect pillRectLocal() const;

    QString m_displayName;
    QPixmap m_avatar;
    QMenu* m_menu = nullptr;
    bool m_hovered = false;
};

class LiquidGlassInspectorPanel : public QWidget {
    Q_OBJECT

   public:
    explicit LiquidGlassInspectorPanel(QWidget* parent = nullptr);

    void setInstance(BaseInstance* instance, const QIcon& icon, const QString& versionText, const QString& totalPlaytimeText);
    void setInstanceIcon(const QIcon& icon);
    void setTotalPlaytimeText(const QString& text);
    void setRunningState(bool running);
    void setMoreMenu(QMenu* menu);
    void setFolderMenu(QMenu* menu);
    void setExportMenu(QMenu* menu);
    void syncPlatformButtons();

#ifdef Q_OS_MACOS
    QList<MacLiquidGlass::NativeButtonSpec> collectNativeButtons(QWidget* rootWindow) const;
#endif

   signals:
    void changeIconRequested();
    void renameRequested();
    void launchRequested();
    void killRequested();
    void editRequested();
    void folderRequested();
    void exportRequested();
    void duplicateRequested();
    void shortcutRequested();
    void deleteRequested();

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void changeEvent(QEvent* event) override;

   private:
    void refreshPlatformColors();
    QAbstractButton* m_iconBtn = nullptr;
    QLabel* m_titleLabel = nullptr;
    QWidget* m_moreAnchor = nullptr;
    QWidget* m_playAnchor = nullptr;
    QWidget* m_killAnchor = nullptr;
    LiquidGlassIconButton* m_moreBtn = nullptr;
    QAbstractButton* m_playHexBtn = nullptr;
    LiquidGlassIconButton* m_killBtn = nullptr;
    QMenu* m_moreMenu = nullptr;

    LiquidGlassIconButton* m_editBtn = nullptr;
    LiquidGlassIconButton* m_folderBtn = nullptr;
    LiquidGlassIconButton* m_exportBtn = nullptr;
    LiquidGlassIconButton* m_duplicateBtn = nullptr;
    LiquidGlassIconButton* m_shortcutBtn = nullptr;
    LiquidGlassIconButton* m_deleteBtn = nullptr;

    QLabel* m_versionLabel = nullptr;
    QLabel* m_lastPlayedLabel = nullptr;
    QLabel* m_lastDurationLabel = nullptr;
    QLabel* m_totalPlayedLabel = nullptr;
    QLabel* m_totalPlaytimeLabel = nullptr;

    QIcon m_currentIcon;
    bool m_hasInstance = false;
    bool m_isRunning = false;
};
