#include "pch.h"
#include "MainWindow.xaml.h"

#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif

#include "Startup.h"
#include "StartupDiagnostics.h"

#include <winrt/AntiShmirus.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Microsoft.UI.Xaml.h>

namespace winrt::AntiShmirus::implementation
{
    using namespace Microsoft::UI::Xaml;

    MainWindow::MainWindow()
    {
        AntiShmirus_Dbg(L"MainWindow constructor entered");

        InitializeComponent();

        Title(L"AntiShmirus");

        AntiShmirus_Dbg(L"MainWindow constructor finished");
    }

    void MainWindow::CompleteDeferredStartup()
    {
        EnsureTrayInstalled();
    }

    void MainWindow::EnsureTrayInstalled()
    {
        if (m_tray)
        {
            return;
        }

        m_hwnd = GetBridgeWindowHandle();

        if (!m_hwnd)
        {
            DispatcherQueue().TryEnqueue(
                Microsoft::UI::Dispatching::DispatcherQueuePriority::Normal,
                [this]() { EnsureTrayInstalled(); });

            return;
        }

        m_tray = std::make_unique<TrayIcon>();

        m_tray->Install(
            [this]() { ShowAndActivateMainWindow(); },
            [this]() { RequestFullExit(); });

        if (AntiShmirus_ShouldStartHidden())
        {
            HideMainWindow();
        }
    }

    void MainWindow::OnFileExitClick(
        winrt::Windows::Foundation::IInspectable const&,
        winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
    {
        RequestFullExit();
    }

    HWND MainWindow::GetBridgeWindowHandle()
    {
        winrt::AntiShmirus::MainWindow const projected{ *this };

        winrt::com_ptr<IWindowNative> interop;

        winrt::check_hresult(
            winrt::get_unknown(projected)->QueryInterface(
                IID_PPV_ARGS(interop.put())));

        HWND hwnd{};
        winrt::check_hresult(interop->get_WindowHandle(&hwnd));

        return hwnd;
    }

    void MainWindow::ShowAndActivateMainWindow()
    {
        if (m_hwnd)
        {
            ::ShowWindow(m_hwnd, SW_SHOW);
        }

        winrt::Microsoft::UI::Xaml::Window window{ *this };
        window.Activate();
    }

    void MainWindow::HideMainWindow()
    {
        if (m_hwnd)
        {
            ::ShowWindow(m_hwnd, SW_HIDE);
        }
    }

    void MainWindow::RequestFullExit()
    {
        if (m_tray)
        {
            m_tray->Remove();
        }

        winrt::Microsoft::UI::Xaml::Application::Current().Exit();
    }
}