#pragma once

#include "MainWindow.g.h"
#include "TrayIcon.h"

#include <memory>

namespace winrt::AntiShmirus::implementation
{
    struct MainWindow : MainWindowT<MainWindow>
    {
        MainWindow();

        void OnFileExitClick(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::RoutedEventArgs const& args);

        /** Call from App::OnLaunched immediately after Activate() so tray/HWND hooks install before WM_CLOSE can tear down. */
        void CompleteDeferredStartup();

    private:
        void EnsureTrayInstalled();
        HWND GetBridgeWindowHandle();
        void ShowAndActivateMainWindow();
        void HideMainWindow();
        void RequestFullExit();

        std::unique_ptr<TrayIcon> m_tray;
        HWND m_hwnd{};
        int m_trayHwndWaitAttempts{};
    };
}

namespace winrt::AntiShmirus::factory_implementation
{
    struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
    {
    };
}
