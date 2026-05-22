#include "pch.h"
#include "TrayIcon.h"
#include "resource.h"

#include <shellapi.h>

namespace
{
    constexpr wchar_t kTrayMessageWindowClass[] = L"AntiShmirusTrayMessageWindow";
    constexpr UINT kTrayCallbackMessage = WM_APP + 77;
    constexpr UINT_PTR kTrayIconId = 1;

    enum TrayMenuIds : UINT
    {
        kIdTrayOpen = 10001,
        kIdTrayExit = 10002,
    };
}

TrayIcon::~TrayIcon()
{
    Remove();
}

void TrayIcon::Install(VoidCallback onOpen, VoidCallback onExit)
{
    Remove();

    m_onOpen = std::move(onOpen);
    m_onExit = std::move(onExit);

    m_trayCallbackMessage = kTrayCallbackMessage;
    m_taskbarCreatedMessage = ::RegisterWindowMessageW(L"TaskbarCreated");

    if (!CreateMessageWindow())
    {
        ::MessageBoxW(
            nullptr,
            L"\u041D\u0435 \u0443\u0434\u0430\u043B\u043E\u0441\u044C "
            L"\u0441\u043E\u0437\u0434\u0430\u0442\u044C "
            L"\u0441\u043A\u0440\u044B\u0442\u043E\u0435 \u043E\u043A\u043D\u043E "
            L"\u0434\u043B\u044F \u0442\u0440\u0435\u0439-\u0438\u043A\u043E\u043D\u043A\u0438.",
            L"AntiShmirus",
            MB_OK | MB_ICONERROR);

        return;
    }

    RecreateNotifyIcon();
}

bool TrayIcon::CreateMessageWindow()
{
    HINSTANCE instance = ::GetModuleHandleW(nullptr);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = &TrayIcon::MessageWindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = kTrayMessageWindowClass;

    ::RegisterClassExW(&wc);

    m_messageHwnd = ::CreateWindowExW(
        0,
        kTrayMessageWindowClass,
        L"AntiShmirusTrayMessageWindow",
        0,
        0,
        0,
        0,
        0,
        HWND_MESSAGE,
        nullptr,
        instance,
        this);

    return m_messageHwnd != nullptr;
}

void TrayIcon::DestroyMessageWindow()
{
    if (m_messageHwnd)
    {
        ::DestroyWindow(m_messageHwnd);
        m_messageHwnd = nullptr;
    }
}

void TrayIcon::NotifyDelete()
{
    if (m_installed)
    {
        m_notifyData.uFlags = 0;
        ::Shell_NotifyIconW(NIM_DELETE, &m_notifyData);
        m_installed = false;
    }

    if (m_notifyData.hIcon)
    {
        ::DestroyIcon(m_notifyData.hIcon);
        m_notifyData.hIcon = nullptr;
    }

    ZeroMemory(&m_notifyData, sizeof(m_notifyData));
}

void TrayIcon::Remove()
{
    NotifyDelete();
    DestroyMessageWindow();

    m_onOpen = nullptr;
    m_onExit = nullptr;
}

void TrayIcon::RecreateNotifyIcon()
{
    if (!m_messageHwnd)
    {
        return;
    }

    NotifyDelete();

    m_notifyData.cbSize = sizeof(m_notifyData);
    m_notifyData.hWnd = m_messageHwnd;
    m_notifyData.uID = static_cast<UINT>(kTrayIconId);
    m_notifyData.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    m_notifyData.uCallbackMessage = m_trayCallbackMessage;

    m_notifyData.hIcon = reinterpret_cast<HICON>(::LoadImageW(
        ::GetModuleHandleW(nullptr),
        MAKEINTRESOURCEW(IDI_APP),
        IMAGE_ICON,
        ::GetSystemMetrics(SM_CXSMICON),
        ::GetSystemMetrics(SM_CYSMICON),
        LR_DEFAULTCOLOR));

    if (!m_notifyData.hIcon)
    {
        m_notifyData.hIcon = ::LoadIconW(nullptr, IDI_APPLICATION);
    }

    ::wcscpy_s(m_notifyData.szTip, L"AntiShmirus");

    if (::Shell_NotifyIconW(NIM_ADD, &m_notifyData))
    {
        m_installed = true;
    }
}

void TrayIcon::ShowTrayContextMenu()
{
    if (!m_messageHwnd)
    {
        return;
    }

    HMENU menu = ::CreatePopupMenu();

    if (!menu)
    {
        return;
    }

    ::AppendMenuW(
        menu,
        MF_STRING,
        kIdTrayOpen,
        L"\u041E\u0442\u043A\u0440\u044B\u0442\u044C");

    ::AppendMenuW(
        menu,
        MF_STRING,
        kIdTrayExit,
        L"\u0412\u044B\u0445\u043E\u0434");

    POINT cursor{};
    ::GetCursorPos(&cursor);

    ::SetForegroundWindow(m_messageHwnd);

    ::TrackPopupMenu(
        menu,
        TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN,
        cursor.x,
        cursor.y,
        0,
        m_messageHwnd,
        nullptr);

    ::PostMessageW(m_messageHwnd, WM_NULL, 0, 0);

    ::DestroyMenu(menu);
}

LRESULT CALLBACK TrayIcon::MessageWindowProc(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam)
{
    TrayIcon* self = nullptr;

    if (message == WM_NCCREATE)
    {
        auto createStruct =
            reinterpret_cast<CREATESTRUCTW*>(lParam);

        self =
            reinterpret_cast<TrayIcon*>(createStruct->lpCreateParams);

        ::SetWindowLongPtrW(
            hwnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(self));
    }
    else
    {
        self = reinterpret_cast<TrayIcon*>(
            ::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (!self)
    {
        return ::DefWindowProcW(hwnd, message, wParam, lParam);
    }

    if (message == self->m_trayCallbackMessage)
    {
        switch (LOWORD(lParam))
        {
        case WM_LBUTTONUP:
            if (self->m_onOpen)
            {
                self->m_onOpen();
            }
            return 0;

        case WM_RBUTTONUP:
            self->ShowTrayContextMenu();
            return 0;
        }
    }

    if (self->m_taskbarCreatedMessage != 0 &&
        message == self->m_taskbarCreatedMessage)
    {
        self->RecreateNotifyIcon();
        return 0;
    }

    if (message == WM_COMMAND)
    {
        switch (LOWORD(wParam))
        {
        case kIdTrayOpen:
            if (self->m_onOpen)
            {
                self->m_onOpen();
            }
            return 0;

        case kIdTrayExit:
            if (self->m_onExit)
            {
                self->m_onExit();
            }
            return 0;
        }
    }

    return ::DefWindowProcW(hwnd, message, wParam, lParam);
}