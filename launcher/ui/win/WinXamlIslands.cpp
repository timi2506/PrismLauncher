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

#include "WinXamlIslands.h"
#include "WinFluent.h"

#if defined(Q_OS_WIN) && defined(_MSC_VER) && defined(PRISM_ENABLE_WIN_XAML_ISLANDS)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef GetCurrentTime
#undef GetCurrentTime
#endif

#pragma warning(push, 0)
#include <windows.ui.xaml.hosting.desktopwindowxamlsource.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.Text.h>
#include <winrt/Windows.UI.Xaml.Controls.Primitives.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Hosting.h>
#include <winrt/Windows.UI.Xaml.Input.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.h>
#pragma warning(pop)

#include <QEvent>
#include <QMetaObject>
#include <QPointer>
#include <QResizeEvent>
#include <QShowEvent>
#include <algorithm>
#include <cmath>

namespace {

namespace WUX = winrt::Windows::UI::Xaml;
namespace WUXC = winrt::Windows::UI::Xaml::Controls;
namespace WUXH = winrt::Windows::UI::Xaml::Hosting;
namespace WUXI = winrt::Windows::UI::Xaml::Input;
namespace WUXM = winrt::Windows::UI::Xaml::Media;
namespace WUT = winrt::Windows::UI::Text;

bool ensureXamlManagerInitialized()
{
    if (!WinFluent::supportsXamlIslands()) {
        return false;
    }

    static bool s_attempted = false;
    static bool s_initialized = false;
    static WUXH::WindowsXamlManager s_manager{ nullptr };

    if (s_attempted) {
        return s_initialized;
    }
    s_attempted = true;

    try {
        s_manager = WUXH::WindowsXamlManager::InitializeForCurrentThread();
        s_initialized = static_cast<bool>(s_manager);
    } catch (...) {
        s_initialized = false;
    }
    return s_initialized;
}

WUX::Style tryAccentButtonStyle()
{
    try {
        if (auto app = WUX::Application::Current()) {
            if (auto res = app.Resources().TryLookup(winrt::box_value(L"AccentButtonStyle"))) {
                return res.try_as<WUX::Style>();
            }
        }
    } catch (...) {
    }
    return nullptr;
}

template <typename BaseWidget>
class XamlIslandWidgetBase : public BaseWidget {
   public:
    explicit XamlIslandWidgetBase(QWidget* parent = nullptr) : BaseWidget(parent)
    {
        this->setAttribute(Qt::WA_NativeWindow, true);
    }

    ~XamlIslandWidgetBase() override
    {
        if (m_source) {
            try {
                m_source.Close();
            } catch (...) {
            }
            m_source = nullptr;
        }
        m_islandHwnd = nullptr;
    }

   protected:
    bool initIsland(const WUX::UIElement& root)
    {
        try {
            HWND hostHwnd = reinterpret_cast<HWND>(this->winId());
            if (!hostHwnd) {
                return false;
            }
            m_source = WUXH::DesktopWindowXamlSource();
            auto interop = m_source.as<IDesktopWindowXamlSourceNative>();
            if (FAILED(interop->AttachToWindow(hostHwnd))) {
                return false;
            }
            if (FAILED(interop->get_WindowHandle(&m_islandHwnd)) || !m_islandHwnd) {
                return false;
            }
            m_root = root.try_as<WUX::FrameworkElement>();
            m_source.Content(root);
            applyThemeToRoot();
            syncIslandGeometry();
            return true;
        } catch (...) {
            return false;
        }
    }

    void applyThemeToRoot()
    {
        if (!m_root) {
            return;
        }
        try {
            m_root.RequestedTheme(WinFluent::isSystemDarkMode() ? WUX::ElementTheme::Dark : WUX::ElementTheme::Light);
        } catch (...) {
        }
    }

    QPoint popupPosBelow(const WUX::FrameworkElement& element) const
    {
        try {
            auto transform = element.TransformToVisual(nullptr);
            auto pt = transform.TransformPoint(winrt::Windows::Foundation::Point{ 0.0f, static_cast<float>(element.ActualHeight()) });
            return this->mapToGlobal(QPoint(static_cast<int>(std::lround(pt.X)), static_cast<int>(std::lround(pt.Y)) + 2));
        } catch (...) {
            return this->mapToGlobal(QPoint(0, this->height()));
        }
    }

    void resizeEvent(QResizeEvent* event) override
    {
        BaseWidget::resizeEvent(event);
        syncIslandGeometry();
    }

    void showEvent(QShowEvent* event) override
    {
        BaseWidget::showEvent(event);
        syncIslandGeometry();
    }

   private:
    void syncIslandGeometry()
    {
        if (!m_islandHwnd) {
            return;
        }
        const qreal dpr = this->devicePixelRatioF();
        const int w = std::max(1, static_cast<int>(std::lround(this->width() * dpr)));
        const int h = std::max(1, static_cast<int>(std::lround(this->height() * dpr)));
        SetWindowPos(m_islandHwnd, HWND_TOP, 0, 0, w, h, SWP_SHOWWINDOW | SWP_NOACTIVATE);
    }

    WUXH::DesktopWindowXamlSource m_source{ nullptr };
    WUX::FrameworkElement m_root{ nullptr };
    HWND m_islandHwnd = nullptr;
};

class MainCommandBarHostImpl final : public XamlIslandWidgetBase<WinXamlIslands::MainCommandBarHost> {
   public:
    explicit MainCommandBarHostImpl(const WinXamlIslands::MainCommandBarCallbacks& callbacks, QWidget* parent = nullptr)
        : XamlIslandWidgetBase(parent), m_callbacks(callbacks)
    {
        setFixedHeight(46);
    }

    bool initialize()
    {
        try {
            WUXC::Grid root;
            root.Background(WUXM::SolidColorBrush(winrt::Windows::UI::Colors::Transparent()));
            root.Padding(WUX::ThicknessHelper::FromLengths(12, 4, 12, 4));

            WUXC::ColumnDefinition colLeft;
            colLeft.Width(WUX::GridLengthHelper::Auto());
            WUXC::ColumnDefinition colMid;
            colMid.Width(WUX::GridLengthHelper::FromValueAndType(1.0, WUX::GridUnitType::Star));
            WUXC::ColumnDefinition colRight;
            colRight.Width(WUX::GridLengthHelper::Auto());
            root.ColumnDefinitions().Append(colLeft);
            root.ColumnDefinitions().Append(colMid);
            root.ColumnDefinitions().Append(colRight);

            WUXC::StackPanel leftPanel;
            leftPanel.Orientation(WUXC::Orientation::Horizontal);
            leftPanel.Spacing(6.0);
            leftPanel.VerticalAlignment(WUX::VerticalAlignment::Center);

            WUXC::Button addBtn;
            if (auto accent = tryAccentButtonStyle()) {
                addBtn.Style(accent);
            }
            WUXC::StackPanel addContent;
            addContent.Orientation(WUXC::Orientation::Horizontal);
            addContent.Spacing(6.0);
            WUXC::SymbolIcon addIcon(WUXC::Symbol::Add);
            WUXC::TextBlock addText;
            addText.Text(L"Add Instance");
            addText.VerticalAlignment(WUX::VerticalAlignment::Center);
            addContent.Children().Append(addIcon);
            addContent.Children().Append(addText);
            addBtn.Content(addContent);
            addBtn.Padding(WUX::ThicknessHelper::FromLengths(10, 5, 12, 5));
            QPointer<MainCommandBarHostImpl> guard(this);
            addBtn.Click([guard](auto const&, auto const&) {
                if (guard) {
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard]() {
                            if (guard && guard->m_callbacks.onAddInstance) {
                                guard->m_callbacks.onAddInstance();
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
            leftPanel.Children().Append(addBtn);

            WUXC::CommandBar leftBar;
            leftBar.DefaultLabelPosition(WUXC::CommandBarDefaultLabelPosition::Right);
            leftBar.OverflowButtonVisibility(WUXC::CommandBarOverflowButtonVisibility::Collapsed);
            leftBar.Background(WUXM::SolidColorBrush(winrt::Windows::UI::Colors::Transparent()));

            m_foldersBtn = WUXC::AppBarButton();
            m_foldersBtn.Icon(WUXC::SymbolIcon(WUXC::Symbol::Folder));
            m_foldersBtn.Label(L"Folders");
            m_foldersBtn.Click([guard](auto const&, auto const&) {
                if (guard) {
                    const QPoint pos = guard->popupPosBelow(guard->m_foldersBtn);
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard, pos]() {
                            if (guard && guard->m_callbacks.onFolders) {
                                guard->m_callbacks.onFolders(pos);
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
            leftBar.PrimaryCommands().Append(m_foldersBtn);

            WUXC::AppBarButton settingsBtn;
            settingsBtn.Icon(WUXC::SymbolIcon(WUXC::Symbol::Setting));
            settingsBtn.Label(L"Settings");
            settingsBtn.Click([guard](auto const&, auto const&) {
                if (guard) {
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard]() {
                            if (guard && guard->m_callbacks.onSettings) {
                                guard->m_callbacks.onSettings();
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
            leftBar.PrimaryCommands().Append(settingsBtn);

            m_newsBtn = WUXC::AppBarButton();
            m_newsBtn.Icon(WUXC::SymbolIcon(WUXC::Symbol::Document));
            m_newsBtn.Label(L"News");
            m_newsBtn.Click([guard](auto const&, auto const&) {
                if (guard) {
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard]() {
                            if (guard && guard->m_callbacks.onNews) {
                                guard->m_callbacks.onNews();
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
            leftBar.PrimaryCommands().Append(m_newsBtn);

            m_updateBtn = WUXC::AppBarButton();
            m_updateBtn.Icon(WUXC::SymbolIcon(WUXC::Symbol::Sync));
            m_updateBtn.Label(L"Update");
            m_updateBtn.Click([guard](auto const&, auto const&) {
                if (guard) {
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard]() {
                            if (guard && guard->m_callbacks.onUpdate) {
                                guard->m_callbacks.onUpdate();
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
            leftBar.PrimaryCommands().Append(m_updateBtn);

            leftPanel.Children().Append(leftBar);
            WUXC::Grid::SetColumn(leftPanel, 0);
            root.Children().Append(leftPanel);

            WUXC::CommandBar rightBar;
            rightBar.DefaultLabelPosition(WUXC::CommandBarDefaultLabelPosition::Right);
            rightBar.OverflowButtonVisibility(WUXC::CommandBarOverflowButtonVisibility::Collapsed);
            rightBar.Background(WUXM::SolidColorBrush(winrt::Windows::UI::Colors::Transparent()));
            rightBar.VerticalAlignment(WUX::VerticalAlignment::Center);

            m_catBtn = WUXC::AppBarToggleButton();
            m_catBtn.Icon(WUXC::SymbolIcon(WUXC::Symbol::Favorite));
            WUXC::ToolTipService::SetToolTip(m_catBtn, winrt::box_value(L"Toggle cat"));
            auto onCatToggle = [guard](auto const&, auto const&) {
                if (guard && !guard->m_updatingCat) {
                    const bool checked = guard->m_catBtn.IsChecked() && guard->m_catBtn.IsChecked().Value();
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard, checked]() {
                            if (guard && guard->m_callbacks.onCatToggled) {
                                guard->m_callbacks.onCatToggled(checked);
                            }
                        },
                        Qt::QueuedConnection);
                }
            };
            m_catBtn.Checked(onCatToggle);
            m_catBtn.Unchecked(onCatToggle);
            rightBar.PrimaryCommands().Append(m_catBtn);

            m_helpBtn = WUXC::AppBarButton();
            m_helpBtn.Icon(WUXC::SymbolIcon(WUXC::Symbol::Help));
            m_helpBtn.Label(L"Help");
            m_helpBtn.Click([guard](auto const&, auto const&) {
                if (guard) {
                    const QPoint pos = guard->popupPosBelow(guard->m_helpBtn);
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard, pos]() {
                            if (guard && guard->m_callbacks.onHelp) {
                                guard->m_callbacks.onHelp(pos);
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
            rightBar.PrimaryCommands().Append(m_helpBtn);

            WUXC::Grid::SetColumn(rightBar, 2);
            root.Children().Append(rightBar);

            return initIsland(root);
        } catch (...) {
            return false;
        }
    }

    void setUpdateState(bool visible, bool enabled) override
    {
        if (!m_updateBtn) {
            return;
        }
        try {
            m_updateBtn.Visibility(visible ? WUX::Visibility::Visible : WUX::Visibility::Collapsed);
            m_updateBtn.IsEnabled(enabled);
        } catch (...) {
        }
    }

    void setCatState(bool visible, bool checked) override
    {
        if (!m_catBtn) {
            return;
        }
        try {
            m_updatingCat = true;
            m_catBtn.Visibility(visible ? WUX::Visibility::Visible : WUX::Visibility::Collapsed);
            m_catBtn.IsChecked(winrt::box_value(checked));
            m_updatingCat = false;
        } catch (...) {
            m_updatingCat = false;
        }
    }

    void setNewsTooltip(const QString& text) override
    {
        if (!m_newsBtn) {
            return;
        }
        try {
            const QString tip = text.isEmpty() ? tr("News") : text;
            WUXC::ToolTipService::SetToolTip(m_newsBtn, winrt::box_value(reinterpret_cast<const wchar_t*>(tip.utf16())));
        } catch (...) {
        }
    }

    void syncSystemTheme() override { applyThemeToRoot(); }

   private:
    WinXamlIslands::MainCommandBarCallbacks m_callbacks;
    WUXC::AppBarButton m_foldersBtn{ nullptr };
    WUXC::AppBarButton m_newsBtn{ nullptr };
    WUXC::AppBarButton m_updateBtn{ nullptr };
    WUXC::AppBarToggleButton m_catBtn{ nullptr };
    WUXC::AppBarButton m_helpBtn{ nullptr };
    bool m_updatingCat = false;
};

class ConsoleCommandBarHostImpl final : public XamlIslandWidgetBase<WinXamlIslands::ConsoleCommandBarHost> {
   public:
    explicit ConsoleCommandBarHostImpl(const WinXamlIslands::ConsoleCommandBarCallbacks& callbacks, QWidget* parent = nullptr)
        : XamlIslandWidgetBase(parent), m_callbacks(callbacks)
    {
        setFixedHeight(52);
    }

    bool initialize()
    {
        try {
            WUXC::Grid root;
            root.Background(WUXM::SolidColorBrush(winrt::Windows::UI::Colors::Transparent()));
            root.Padding(WUX::ThicknessHelper::FromLengths(12, 4, 14, 4));

            WUXC::ColumnDefinition colTitle;
            colTitle.Width(WUX::GridLengthHelper::FromValueAndType(1.0, WUX::GridUnitType::Star));
            WUXC::ColumnDefinition colActions;
            colActions.Width(WUX::GridLengthHelper::Auto());
            root.ColumnDefinitions().Append(colTitle);
            root.ColumnDefinitions().Append(colActions);

            WUXC::StackPanel titleCol;
            titleCol.VerticalAlignment(WUX::VerticalAlignment::Center);
            m_titleBlock = WUXC::TextBlock();
            m_titleBlock.FontSize(15.0);
            m_titleBlock.FontWeight(WUT::FontWeights::SemiBold());
            m_titleBlock.TextTrimming(WUX::TextTrimming::CharacterEllipsis);
            m_subtitleBlock = WUXC::TextBlock();
            m_subtitleBlock.FontSize(11.5);
            m_subtitleBlock.Opacity(0.68);
            m_subtitleBlock.TextTrimming(WUX::TextTrimming::CharacterEllipsis);
            titleCol.Children().Append(m_titleBlock);
            titleCol.Children().Append(m_subtitleBlock);
            WUXC::Grid::SetColumn(titleCol, 0);
            root.Children().Append(titleCol);

            WUXC::StackPanel actions;
            actions.Orientation(WUXC::Orientation::Horizontal);
            actions.Spacing(6.0);
            actions.VerticalAlignment(WUX::VerticalAlignment::Center);

            WUXC::StackPanel splitLaunch;
            splitLaunch.Orientation(WUXC::Orientation::Horizontal);
            splitLaunch.Spacing(1.0);

            m_launchBtn = WUXC::Button();
            if (auto accent = tryAccentButtonStyle()) {
                m_launchBtn.Style(accent);
            }
            m_launchBtn.Padding(WUX::ThicknessHelper::FromLengths(10, 5, 10, 5));
            WUXC::StackPanel launchContent;
            launchContent.Orientation(WUXC::Orientation::Horizontal);
            launchContent.Spacing(6.0);
            m_launchIcon = WUXC::SymbolIcon(WUXC::Symbol::Play);
            m_launchText = WUXC::TextBlock();
            m_launchText.Text(L"Launch");
            m_launchText.VerticalAlignment(WUX::VerticalAlignment::Center);
            launchContent.Children().Append(m_launchIcon);
            launchContent.Children().Append(m_launchText);
            m_launchBtn.Content(launchContent);

            QPointer<ConsoleCommandBarHostImpl> guard(this);
            m_launchBtn.Click([guard](auto const&, auto const&) {
                if (guard) {
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard]() {
                            if (!guard) {
                                return;
                            }
                            if (guard->m_running && guard->m_callbacks.onRestart) {
                                guard->m_callbacks.onRestart();
                            } else if (!guard->m_running && guard->m_callbacks.onLaunch) {
                                guard->m_callbacks.onLaunch();
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
            m_launchBtn.RightTapped([guard](auto const&, WUXI::RightTappedRoutedEventArgs const& e) {
                e.Handled(true);
                if (guard) {
                    const QPoint pos = guard->popupPosBelow(guard->m_launchBtn);
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard, pos]() {
                            if (guard && guard->m_callbacks.onLaunchMenu) {
                                guard->m_callbacks.onLaunchMenu(pos);
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
            splitLaunch.Children().Append(m_launchBtn);

            m_launchMenuBtn = WUXC::Button();
            if (auto accent = tryAccentButtonStyle()) {
                m_launchMenuBtn.Style(accent);
            }
            m_launchMenuBtn.Padding(WUX::ThicknessHelper::FromLengths(6, 5, 6, 5));
            WUXC::FontIcon chev;
            chev.FontFamily(WUXM::FontFamily(L"Segoe MDL2 Assets"));
            chev.Glyph(L"\uE70D");
            chev.FontSize(11.0);
            m_launchMenuBtn.Content(chev);
            m_launchMenuBtn.Click([guard](auto const&, auto const&) {
                if (guard) {
                    const QPoint pos = guard->popupPosBelow(guard->m_launchBtn);
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard, pos]() {
                            if (guard && guard->m_callbacks.onLaunchMenu) {
                                guard->m_callbacks.onLaunchMenu(pos);
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
            splitLaunch.Children().Append(m_launchMenuBtn);
            actions.Children().Append(splitLaunch);

            m_killBtn = WUXC::Button();
            m_killBtn.Padding(WUX::ThicknessHelper::FromLengths(10, 5, 10, 5));
            WUXC::StackPanel killContent;
            killContent.Orientation(WUXC::Orientation::Horizontal);
            killContent.Spacing(6.0);
            killContent.Children().Append(WUXC::SymbolIcon(WUXC::Symbol::Stop));
            WUXC::TextBlock killText;
            killText.Text(L"Kill");
            killText.VerticalAlignment(WUX::VerticalAlignment::Center);
            killContent.Children().Append(killText);
            m_killBtn.Content(killContent);
            m_killBtn.Click([guard](auto const&, auto const&) {
                if (guard) {
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard]() {
                            if (guard && guard->m_callbacks.onKill) {
                                guard->m_callbacks.onKill();
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
            actions.Children().Append(m_killBtn);

            WUXC::Button helpBtn;
            helpBtn.Padding(WUX::ThicknessHelper::FromLengths(8, 5, 8, 5));
            helpBtn.Content(WUXC::SymbolIcon(WUXC::Symbol::Help));
            helpBtn.Click([guard](auto const&, auto const&) {
                if (guard) {
                    QMetaObject::invokeMethod(
                        guard.data(),
                        [guard]() {
                            if (guard && guard->m_callbacks.onHelp) {
                                guard->m_callbacks.onHelp();
                            }
                        },
                        Qt::QueuedConnection);
                }
            });
            actions.Children().Append(helpBtn);

            WUXC::Grid::SetColumn(actions, 1);
            root.Children().Append(actions);

            return initIsland(root);
        } catch (...) {
            return false;
        }
    }

    void updateState(const QString& instanceName, const QString& pageName, bool running, bool canLaunch, bool canRestart) override
    {
        m_running = running;
        try {
            if (m_titleBlock) {
                m_titleBlock.Text(reinterpret_cast<const wchar_t*>(instanceName.utf16()));
            }
            if (m_subtitleBlock) {
                m_subtitleBlock.Text(reinterpret_cast<const wchar_t*>(pageName.utf16()));
                m_subtitleBlock.Visibility(pageName.isEmpty() ? WUX::Visibility::Collapsed : WUX::Visibility::Visible);
            }
            if (m_launchIcon) {
                m_launchIcon.Symbol(running ? WUXC::Symbol::Refresh : WUXC::Symbol::Play);
            }
            if (m_launchText) {
                m_launchText.Text(running ? L"Restart" : L"Launch");
            }
            if (m_launchBtn) {
                m_launchBtn.IsEnabled(running ? canRestart : canLaunch);
            }
            if (m_launchMenuBtn) {
                m_launchMenuBtn.IsEnabled(canLaunch);
            }
            if (m_killBtn) {
                m_killBtn.IsEnabled(running);
            }
        } catch (...) {
        }
    }

    void syncSystemTheme() override { applyThemeToRoot(); }

   private:
    WinXamlIslands::ConsoleCommandBarCallbacks m_callbacks;
    WUXC::TextBlock m_titleBlock{ nullptr };
    WUXC::TextBlock m_subtitleBlock{ nullptr };
    WUXC::Button m_launchBtn{ nullptr };
    WUXC::Button m_launchMenuBtn{ nullptr };
    WUXC::SymbolIcon m_launchIcon{ nullptr };
    WUXC::TextBlock m_launchText{ nullptr };
    WUXC::Button m_killBtn{ nullptr };
    bool m_running = false;
};

}  // namespace

namespace WinXamlIslands {

bool isAvailable()
{
    return ensureXamlManagerInitialized();
}

MainCommandBarHost* createMainCommandBar(const MainCommandBarCallbacks& callbacks, QWidget* parent)
{
    if (!ensureXamlManagerInitialized()) {
        return nullptr;
    }
    auto* host = new MainCommandBarHostImpl(callbacks, parent);
    if (!host->initialize()) {
        delete host;
        return nullptr;
    }
    return host;
}

ConsoleCommandBarHost* createConsoleCommandBar(const ConsoleCommandBarCallbacks& callbacks, QWidget* parent)
{
    if (!ensureXamlManagerInitialized()) {
        return nullptr;
    }
    auto* host = new ConsoleCommandBarHostImpl(callbacks, parent);
    if (!host->initialize()) {
        delete host;
        return nullptr;
    }
    return host;
}

}  // namespace WinXamlIslands

#else

namespace WinXamlIslands {

bool isAvailable()
{
    return false;
}

MainCommandBarHost* createMainCommandBar(const MainCommandBarCallbacks&, QWidget*)
{
    return nullptr;
}

ConsoleCommandBarHost* createConsoleCommandBar(const ConsoleCommandBarCallbacks&, QWidget*)
{
    return nullptr;
}

}  // namespace WinXamlIslands

#endif
