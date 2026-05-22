#include "pch.h"
#include "App.xaml.h"

#include "RpcClient.h"
#include "ServiceClient.h"

#if __has_include("App.xaml.g.hpp")
#include "App.xaml.g.hpp"
#endif

#include "Startup.h"
#include "StartupDiagnostics.h"

#include <microsoft.ui.xaml.window.h>

#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::AntiShmirus::implementation
{
    App::App()
    {
        AntiShmirus_Dbg(L"App constructor entered");

        this->UnhandledException([](auto const&, Microsoft::UI::Xaml::UnhandledExceptionEventArgs const& e)
            {
                std::wstring msg = L"Unhandled XAML exception\n\n";
                msg += e.Message().c_str();

                MessageBoxW(
                    nullptr,
                    msg.c_str(),
                    L"AntiShmirus",
                    MB_OK | MB_ICONERROR);
            });

        InitializeComponent();

        AntiShmirus_Dbg(L"App constructor finished");
    }

    void App::OnLaunched([[maybe_unused]] LaunchActivatedEventArgs const&)
    {
        AntiShmirus_Dbg(L"OnLaunched entered");

        if (!EnsureServiceOrExitIfNeeded())
        {
            Application::Current().Exit();
            return;
        }

        try
        {
            Application::Current().DispatcherShutdownMode(
                DispatcherShutdownMode::OnExplicitShutdown);

            m_window = Microsoft::UI::Xaml::Window();
            m_window.Title(L"AntiShmirus");

            auto panel = Microsoft::UI::Xaml::Controls::StackPanel();
            panel.HorizontalAlignment(Microsoft::UI::Xaml::HorizontalAlignment::Center);
            panel.VerticalAlignment(Microsoft::UI::Xaml::VerticalAlignment::Center);
            panel.Spacing(12);

            auto fileText = Microsoft::UI::Xaml::Controls::TextBlock();
            fileText.Text(L"File");
            fileText.FontSize(18);
            fileText.HorizontalAlignment(Microsoft::UI::Xaml::HorizontalAlignment::Center);

            auto exitButton = Microsoft::UI::Xaml::Controls::Button();
            exitButton.Content(winrt::box_value(L"Exit"));
            exitButton.HorizontalAlignment(Microsoft::UI::Xaml::HorizontalAlignment::Center);
            exitButton.Click([this](auto const&, auto const&)
                {
                    ExitApplication();
                });

            auto title = Microsoft::UI::Xaml::Controls::TextBlock();
            title.Text(L"AntiShmirus");
            title.FontSize(28);
            title.HorizontalAlignment(Microsoft::UI::Xaml::HorizontalAlignment::Center);

            auto desc = Microsoft::UI::Xaml::Controls::TextBlock();
            desc.Text(L"Tray background application");
            desc.FontSize(16);
            desc.HorizontalAlignment(Microsoft::UI::Xaml::HorizontalAlignment::Center);

            panel.Children().Append(fileText);
            panel.Children().Append(exitButton);
            panel.Children().Append(title);
            panel.Children().Append(desc);

            m_window.Content(panel);

            m_window.Activate();

            m_hwnd = GetWindowHandle();

            InstallTray();

            if (AntiShmirus_ShouldStartHidden())
            {
                HideMainWindow();
            }
        }
        catch (winrt::hresult_error const& ex)
        {
            wchar_t context[1024]{};

            swprintf_s(
                context,
                L"OnLaunched failed\n\nMessage:\n%ls\n\nHRESULT: 0x%08X",
                ex.message().c_str(),
                static_cast<unsigned int>(ex.code()));

            MessageBoxW(
                nullptr,
                context,
                L"AntiShmirus",
                MB_OK | MB_ICONERROR);

            try
            {
                Application::Current().Exit();
            }
            catch (...)
            {
            }
        }
    }

    HWND App::GetWindowHandle()
    {
        winrt::com_ptr<IWindowNative> nativeWindow;

        winrt::check_hresult(
            winrt::get_unknown(m_window)->QueryInterface(
                IID_PPV_ARGS(nativeWindow.put())));

        HWND hwnd{};

        winrt::check_hresult(
            nativeWindow->get_WindowHandle(&hwnd));

        return hwnd;
    }

    void App::InstallMainMenu()
    {
    }

    void App::InstallTray()
    {
        if (!m_hwnd)
        {
            return;
        }

        m_tray = std::make_unique<TrayIcon>();

        m_tray->Install(
            [this]()
            {
                ShowMainWindow();
            },
            [this]()
            {
                ExitApplication();
            });
    }

    void App::ShowMainWindow()
    {
        if (m_hwnd)
        {
            ::ShowWindow(m_hwnd, SW_SHOW);
            ::SetForegroundWindow(m_hwnd);
        }

        m_window.Activate();
    }

    void App::HideMainWindow()
    {
        if (m_hwnd)
        {
            ::ShowWindow(m_hwnd, SW_HIDE);
        }
    }

    void App::ExitApplication()
    {
        StopServiceViaRpc();

        if (m_tray)
        {
            m_tray->Remove();
            m_tray.reset();
        }

        Application::Current().Exit();
    }
}