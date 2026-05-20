#pragma once

#include <Windows.h>
#include <functional>

class TrayIcon
{
public:
    using VoidCallback = std::function<void()>;

    TrayIcon() = default;
    ~TrayIcon();

    TrayIcon(TrayIcon const&) = delete;
    TrayIcon& operator=(TrayIcon const&) = delete;
    TrayIcon(TrayIcon&&) = delete;
    TrayIcon& operator=(TrayIcon&&) = delete;

    void Install(VoidCallback onOpen, VoidCallback onExit);
    void Remove();

private:
    static LRESULT CALLBACK MessageWindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    bool CreateMessageWindow();
    void DestroyMessageWindow();

    void ShowTrayContextMenu();
    void RecreateNotifyIcon();
    void NotifyDelete();

    HWND m_messageHwnd{ nullptr };
    NOTIFYICONDATAW m_notifyData{};
    UINT m_trayCallbackMessage{ 0 };
    UINT m_taskbarCreatedMessage{ 0 };
    bool m_installed{ false };

    VoidCallback m_onOpen;
    VoidCallback m_onExit;
};