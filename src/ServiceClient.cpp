#include "pch.h"
#include "ServiceClient.h"

#include <windows.h>
#include <tlhelp32.h>
#include <string>

namespace
{
    constexpr wchar_t kServiceName[] = L"AntiShmirusService";

    bool IsServiceRunning()
    {
        SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
        if (!scm)
        {
            return false;
        }

        SC_HANDLE service = OpenServiceW(scm, kServiceName, SERVICE_QUERY_STATUS);
        if (!service)
        {
            CloseServiceHandle(scm);
            return false;
        }

        SERVICE_STATUS_PROCESS status{};
        DWORD bytesNeeded{};

        bool running = false;

        if (QueryServiceStatusEx(
            service,
            SC_STATUS_PROCESS_INFO,
            reinterpret_cast<LPBYTE>(&status),
            sizeof(status),
            &bytesNeeded))
        {
            running = status.dwCurrentState == SERVICE_RUNNING;
        }

        CloseServiceHandle(service);
        CloseServiceHandle(scm);

        return running;
    }

    bool StartServiceAndWait()
    {
        SC_HANDLE scm = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
        if (!scm)
        {
            return false;
        }

        SC_HANDLE service = OpenServiceW(
            scm,
            kServiceName,
            SERVICE_START | SERVICE_QUERY_STATUS);

        if (!service)
        {
            CloseServiceHandle(scm);
            return false;
        }

        StartServiceW(service, 0, nullptr);

        SERVICE_STATUS_PROCESS status{};
        DWORD bytesNeeded{};

        for (int i = 0; i < 30; ++i)
        {
            if (QueryServiceStatusEx(
                service,
                SC_STATUS_PROCESS_INFO,
                reinterpret_cast<LPBYTE>(&status),
                sizeof(status),
                &bytesNeeded))
            {
                if (status.dwCurrentState == SERVICE_RUNNING)
                {
                    CloseServiceHandle(service);
                    CloseServiceHandle(scm);
                    return true;
                }
            }

            Sleep(500);
        }

        CloseServiceHandle(service);
        CloseServiceHandle(scm);

        return false;
    }

    DWORD GetParentProcessId()
    {
        DWORD currentPid = GetCurrentProcessId();

        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE)
        {
            return 0;
        }

        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);

        DWORD parentPid = 0;

        if (Process32FirstW(snapshot, &entry))
        {
            do
            {
                if (entry.th32ProcessID == currentPid)
                {
                    parentPid = entry.th32ParentProcessID;
                    break;
                }
            } while (Process32NextW(snapshot, &entry));
        }

        CloseHandle(snapshot);

        return parentPid;
    }

    std::wstring GetProcessNameByPid(DWORD pid)
    {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE)
        {
            return L"";
        }

        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);

        std::wstring name;

        if (Process32FirstW(snapshot, &entry))
        {
            do
            {
                if (entry.th32ProcessID == pid)
                {
                    name = entry.szExeFile;
                    break;
                }
            } while (Process32NextW(snapshot, &entry));
        }

        CloseHandle(snapshot);

        return name;
    }

    bool WasStartedByService()
    {
        DWORD parentPid = GetParentProcessId();
        if (parentPid == 0)
        {
            return false;
        }

        std::wstring parentName = GetProcessNameByPid(parentPid);

        return _wcsicmp(parentName.c_str(), L"AntiShmirusService.exe") == 0;
    }
}

bool EnsureServiceOrExitIfNeeded()
{
    if (!IsServiceRunning())
    {
        StartServiceAndWait();

        // По ТЗ: если GUI сам поднял службу, он должен завершиться.
        return false;
    }

    if (!WasStartedByService())
    {
        // По ТЗ: если родитель не служба — завершиться.
        return false;
    }

    return true;
}