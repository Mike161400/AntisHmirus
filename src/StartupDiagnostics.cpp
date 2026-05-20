#include "pch.h"
#include "StartupDiagnostics.h"

#include <cwchar>

void AntiShmirus_Dbg(PCWSTR const message)
{
    ::OutputDebugStringW(L"[AntiShmirus] ");
    ::OutputDebugStringW(message ? message : L"(null)");
    ::OutputDebugStringW(L"\r\n");
}

void AntiShmirus_DbgHresult(PCWSTR const title, PCWSTR const context, HRESULT const hr)
{
    wchar_t buffer[768]{};
    ::swprintf_s(
        buffer,
        L"%ls\nHRESULT: 0x%08lX",
        context ? context : L"(null)",
        static_cast<unsigned long>(static_cast<HRESULT>(hr)));
    AntiShmirus_Dbg(buffer);
    ::MessageBoxW(nullptr, buffer, title, MB_OK | MB_ICONERROR);
}
