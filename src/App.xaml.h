#pragma once

#include "App.xaml.g.h"
#include "TrayIcon.h"

#include <memory>

namespace winrt::AntiShmirus::implementation
{
    struct App : AppT<App>
    {
        App();

        void OnLaunched(Microsoft::UI::Xaml::LaunchActivatedEventArgs const&);

    private:
        HWND GetWindowHandle();
        void InstallMainMenu();
        void InstallTray();

        void ShowMainWindow();
        void HideMainWindow();
        void ExitApplication();

        winrt::Microsoft::UI::Xaml::Window m_window{ nullptr };
        std::unique_ptr<TrayIcon> m_tray;
        HWND m_hwnd{};
    };
}