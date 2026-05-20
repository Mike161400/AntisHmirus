#include "pch.h"
#include "App.xaml.h"
#include "Startup.h"
#include "StartupDiagnostics.h"

#include <shellapi.h>

#include <exception>

#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/base.h>

using winrt::Microsoft::UI::Xaml::Application;

static HANDLE g_singleInstanceMutex{ nullptr };
static bool g_startHidden{ false };

// Keeps the WinUI Application object alive for the whole message loop (see Application::Start callback).
// Projected winrt::AntiShmirus::App is not generated for this app; make<implementation::App>() yields Application.
static Application g_application{ nullptr };

void AntiShmirus_ParseCommandLine()
{
    g_startHidden = false;

    int argc = 0;
    LPWSTR* argv = ::CommandLineToArgvW(::GetCommandLineW(), &argc);
    if (!argv)
    {
        AntiShmirus_Dbg(L"ParseCommandLine: CommandLineToArgvW failed");
        return;
    }

    AntiShmirus_Dbg(L"ParseCommandLine: argv dump");
    for (int i = 0; i < argc; ++i)
    {
        wchar_t line[1024]{};
        ::swprintf_s(line, L"  argv[%d]=%ls", i, argv[i] ? argv[i] : L"(null)");
        AntiShmirus_Dbg(line);
        if (argv[i] && (::wcscmp(argv[i], L"--hidden") == 0))
        {
            g_startHidden = true;
        }
    }
    ::LocalFree(argv);

    AntiShmirus_Dbg(g_startHidden ? L"ParseCommandLine: --hidden ENABLED" : L"ParseCommandLine: --hidden NOT set (normal window)");
}

bool AntiShmirus_ShouldStartHidden()
{
    return g_startHidden;
}

bool AntiShmirus_TryEnterSingleInstance()
{
    ::SetLastError(0);
    g_singleInstanceMutex = ::CreateMutexW(nullptr, FALSE, L"Local\\AntiShmirus_SingleInstance_Mutex");
    if (!g_singleInstanceMutex)
    {
        AntiShmirus_DbgHresult(L"AntiShmirus", L"CreateMutexW failed.", HRESULT_FROM_WIN32(::GetLastError()));
        return false;
    }

    DWORD const createError = ::GetLastError();
    if (createError == ERROR_ALREADY_EXISTS)
    {
        AntiShmirus_Dbg(L"TryEnterSingleInstance: mutex already exists (another live instance holds it)");
        ::CloseHandle(g_singleInstanceMutex);
        g_singleInstanceMutex = nullptr;
        return false;
    }

    wchar_t extra[128]{};
    ::swprintf_s(extra, L"TryEnterSingleInstance: mutex created (GetLastError=%lu)", createError);
    AntiShmirus_Dbg(extra);
    return true;
}

void AntiShmirus_ReleaseSingleInstance()
{
    if (g_singleInstanceMutex)
    {
        ::CloseHandle(g_singleInstanceMutex);
        g_singleInstanceMutex = nullptr;
        AntiShmirus_Dbg(L"ReleaseSingleInstance: mutex handle closed");
    }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    AntiShmirus_Dbg(L"wWinMain entered");

    try
    {
        AntiShmirus_ParseCommandLine();

        if (!AntiShmirus_TryEnterSingleInstance())
        {
            ::MessageBoxW(
                nullptr,
                L"AntiShmirus is already running in this session.\n\n"
                L"If you believe this is wrong, check Task Manager for AntiShmirus.exe and end it, then retry.\n"
                L"(A crashed process releases the mutex automatically; this message means another instance still holds it.)",
                L"AntiShmirus",
                MB_OK | MB_ICONINFORMATION);
            return 0;
        }

        AntiShmirus_Dbg(L"init_apartment(single_threaded)");
        winrt::init_apartment(winrt::apartment_type::single_threaded);

        AntiShmirus_Dbg(L"Application::Start (about to call)");
        Application::Start([](auto&&) {
            AntiShmirus_Dbg(L"Application::Start callback entered");
            g_application = winrt::make<winrt::AntiShmirus::implementation::App>();
            AntiShmirus_Dbg(L"Application::Start callback: App object created and stored in g_application");
        });
        AntiShmirus_Dbg(L"Application::Start returned (message loop ended)");
    }
    catch (winrt::hresult_error const& ex)
    {
        wchar_t context[512]{};
        ::swprintf_s(
            context,
            L"winrt::hresult_error in wWinMain\n%ls",
            ex.message().c_str());
        AntiShmirus_DbgHresult(L"AntiShmirus", context, ex.code());
        AntiShmirus_ReleaseSingleInstance();
        return static_cast<int>(ex.code());
    }
    catch (std::exception const& ex)
    {
        ::MessageBoxA(nullptr, ex.what(), "AntiShmirus", MB_OK | MB_ICONERROR);
        AntiShmirus_ReleaseSingleInstance();
        return 1;
    }
    catch (...)
    {
        ::MessageBoxW(nullptr, L"Unknown C++ exception in wWinMain.", L"AntiShmirus", MB_OK | MB_ICONERROR);
        AntiShmirus_ReleaseSingleInstance();
        return 1;
    }

    AntiShmirus_ReleaseSingleInstance();
    return 0;
}
