#include <windows.h>
#include <wtsapi32.h>

#include "SessionLauncher.h"
#include "RpcServer.h"

SERVICE_STATUS g_ServiceStatus{};
SERVICE_STATUS_HANDLE g_StatusHandle{};
HANDLE g_StopEvent{};

void ReportStatus(DWORD state)
{
    g_ServiceStatus.dwCurrentState = state;
    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);
}

DWORD WINAPI ServiceCtrlHandler(
    DWORD control,
    DWORD eventType,
    LPVOID eventData,
    LPVOID)
{
    switch (control)
    {
    case SERVICE_CONTROL_INTERROGATE:
        break;

    case SERVICE_CONTROL_SESSIONCHANGE:
        if (eventType == WTS_SESSION_LOGON ||
            eventType == WTS_SESSION_UNLOCK ||
            eventType == WTS_CONSOLE_CONNECT ||
            eventType == WTS_REMOTE_CONNECT)
        {
            auto sessionInfo = static_cast<WTSSESSION_NOTIFICATION*>(eventData);
            if (sessionInfo)
            {
                LaunchGuiInSession(sessionInfo->dwSessionId);
            }
        }
        break;

    case SERVICE_CONTROL_STOP:
    case SERVICE_CONTROL_SHUTDOWN:
        // По ТЗ Stop / Shutdown не обрабатываем.
        return NO_ERROR;

    default:
        break;
    }

    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);
    return NO_ERROR;
}

void WINAPI ServiceMain(DWORD, LPWSTR*)
{
    g_StatusHandle = RegisterServiceCtrlHandlerExW(
        L"AntiShmirusService",
        ServiceCtrlHandler,
        nullptr);

    if (!g_StatusHandle)
    {
        return;
    }

    g_StopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);

    ZeroMemory(&g_ServiceStatus, sizeof(g_ServiceStatus));

    g_ServiceStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    g_ServiceStatus.dwControlsAccepted = SERVICE_ACCEPT_SESSIONCHANGE;
    g_ServiceStatus.dwCurrentState = SERVICE_START_PENDING;

    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

    ReportStatus(SERVICE_RUNNING);

    Sleep(3000);
    LaunchGuiInAllUserSessions();

    // По ТЗ служба работает, пока RPC-сервер не будет остановлен.
    StartRpcServer(g_StopEvent);

    WaitForSingleObject(g_StopEvent, INFINITE);

    ReportStatus(SERVICE_STOP_PENDING);

    StopRpcServer();
    TerminateStartedGuiProcesses();

    ReportStatus(SERVICE_STOPPED);
}

int wmain()
{
    SERVICE_TABLE_ENTRYW table[]
    {
        {
            const_cast<LPWSTR>(L"AntiShmirusService"),
            ServiceMain
        },
        { nullptr, nullptr }
    };

    StartServiceCtrlDispatcherW(table);

    return 0;
}