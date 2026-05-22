#include "SessionLauncher.h"

#include <windows.h>
#include <wtsapi32.h>
#include <userenv.h>
#include <vector>
#include <string>

#pragma comment(lib, "Wtsapi32.lib")
#pragma comment(lib, "Userenv.lib")

namespace
{
    std::vector<HANDLE> g_guiProcesses;

    std::wstring GetGuiPath()
    {
        wchar_t servicePath[MAX_PATH]{};
        GetModuleFileNameW(nullptr, servicePath, MAX_PATH);

        std::wstring path = servicePath;
        auto pos = path.find_last_of(L"\\/");
        if (pos != std::wstring::npos)
        {
            path = path.substr(0, pos + 1);
        }

        path += L"AntiShmirus.exe";
        return path;
    }
}

void LaunchGuiInSession(DWORD sessionId)
{
    if (sessionId == 0)
    {
        return;
    }

    HANDLE userToken{};
    if (!WTSQueryUserToken(sessionId, &userToken))
    {
        return;
    }

    HANDLE primaryToken{};
    if (!DuplicateTokenEx(
        userToken,
        TOKEN_ALL_ACCESS,
        nullptr,
        SecurityIdentification,
        TokenPrimary,
        &primaryToken))
    {
        CloseHandle(userToken);
        return;
    }

    LPVOID environment{};
    CreateEnvironmentBlock(&environment, primaryToken, FALSE);

    std::wstring guiPath = GetGuiPath();
    std::wstring commandLine = L"\"" + guiPath + L"\" --hidden";

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.lpDesktop = const_cast<LPWSTR>(L"winsta0\\default");

    PROCESS_INFORMATION pi{};

    BOOL ok = CreateProcessAsUserW(
        primaryToken,
        nullptr,
        commandLine.data(),
        nullptr,
        nullptr,
        FALSE,
        CREATE_UNICODE_ENVIRONMENT,
        environment,
        nullptr,
        &si,
        &pi);

    if (environment)
    {
        DestroyEnvironmentBlock(environment);
    }

    CloseHandle(primaryToken);
    CloseHandle(userToken);

    if (ok)
    {
        CloseHandle(pi.hThread);
        g_guiProcesses.push_back(pi.hProcess);
    }
}

void LaunchGuiInAllUserSessions()
{
    PWTS_SESSION_INFOW sessions{};
    DWORD count{};

    if (!WTSEnumerateSessionsW(
        WTS_CURRENT_SERVER_HANDLE,
        0,
        1,
        &sessions,
        &count))
    {
        return;
    }

    for (DWORD i = 0; i < count; ++i)
    {
        if (sessions[i].SessionId == 0)
        {
            continue;
        }

        if (sessions[i].State == WTSActive || sessions[i].State == WTSConnected)
        {
            LaunchGuiInSession(sessions[i].SessionId);
        }
    }

    WTSFreeMemory(sessions);
}

void TerminateStartedGuiProcesses()
{
    for (HANDLE process : g_guiProcesses)
    {
        if (process)
        {
            TerminateProcess(process, 0);
            CloseHandle(process);
        }
    }

    g_guiProcesses.clear();
}