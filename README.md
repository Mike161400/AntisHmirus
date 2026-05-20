# AntiShmirus

**WinUI 3** desktop application using **C++/WinRT** and **CMake** (no MFC, no Qt, no plain Win32 main window). The main UI is WinUI 3; the **notification area (tray)** uses **Win32** only (`Shell_NotifyIconW`, `TrackPopupMenu`, `RegisterWindowMessageW`, window subclassing).

## Prerequisites

- Windows 10 or later (x64 or ARM64)
- **Visual Studio 2022** with the **Desktop development with C++** workload (MSVC, Windows SDK, CMake)
- **NuGet CLI** on your `PATH` (Visual Studio installs `nuget.exe`; CMake runs `nuget install` on `packages.config` during configure)

## Build

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Use `-A ARM64` for an ARM64 build (CMake selects matching Windows App SDK `Bootstrap` lib/DLL paths).

The first configure downloads NuGet packages into `build/packages`. Generated WinUI / C++/WinRT artifacts (for example `App.xaml.g.h`, `MainWindow.g.h`, `XamlMetaDataProvider.g.h`, and related outputs) are written under the build tree by **MIDL**, **cppwinrt**, and the **XAML compiler**; they are not hand-authored in this repository.

## Run

After a successful **Release** or **Debug** build, run `build\Release\AntiShmirus.exe` (or `build\Debug\...`). The output folder is **self-contained** for the Windows App SDK version pinned in `packages.config` (**Microsoft.WindowsAppSDK 1.6.240923002**):

- On each link, CMake **extracts** the four `tools/MSIX/win10-<arch>/*.msix` payloads from that NuGet package and **copies** the runtime DLLs and resources next to the executable (same layout as `<WindowsAppSDKSelfContained>true</WindowsAppSDKSelfContained>` in an MSBuild WinUI project).
- `Microsoft.WindowsAppRuntime.Bootstrap.dll` from `runtimes/win-<arch>/native/` is also copied next to the executable (unpackaged deployment helper).
- The app defines **`MICROSOFT_WINDOWSAPPSDK_SELFCONTAINED=1`**, links **`Microsoft.WindowsAppRuntime.lib`**, and compiles **`UndockedRegFreeWinRT-AutoInitializer.cpp`** so WinRT activation uses the **vendored** runtime beside the EXE instead of requiring the separate **Windows App Runtime 1.6** MSIX (`6000.266.2241.0`) to be preinstalled.
- **Manifest**: the linker merges `src/app.manifest` with the NuGet’s `Microsoft.WindowsAppSdk.Foundation` / `WinUI` / `Microsoft.InteractiveExperiences` manifest fragments (the Foundation fragment is **patched at configure time** to remove an invalid empty `<file name="" />` entry present in the package, which otherwise breaks side-by-side activation).
- `AntiShmirus.pri` is copied next to the executable by the existing post-build step.

For **x64**, pass `-A x64` to CMake so `win10-x64` MSIX payloads and `win-x64` bootstrap paths are used consistently.

### Command-line options

| Argument | Behavior |
|----------|----------|
| *(none)* | Normal startup: tray icon appears and the main window is shown. |
| `--hidden` | Tray icon appears; the main window stays hidden until you open it from the tray. |

### Single instance

Only one copy of the app per user session is allowed. A second launch exits immediately (no window, no tray) using the mutex `Local\AntiShmirus_SingleInstance_Mutex`.

## How to test (assignment checklist)

1. **Normal launch**  
   Run `build\Release\AntiShmirus.exe` with no arguments. Expect the WinUI window, menu **Файл → Выход**, and a tray icon.

2. **Hidden launch**  
   Run `build\Release\AntiShmirus.exe --hidden`. Expect a tray icon only; the main window should stay hidden until you open it from the tray.

3. **Tray left click**  
   Left-click the tray icon. The main window should become visible and active (foreground).

4. **Tray right-click menu**  
   Right-click the tray icon. Expect a context menu with **Открыть** and **Выход**. **Открыть** shows and activates the window; **Выход** terminates the process.

5. **Close button behavior**  
   Click the window’s close (**X**). The window should hide; the process keeps running and the tray icon remains. Restore the window with tray left click or **Открыть**.

6. **Single-instance behavior**  
   Start the app, then start it again (same session). The second process should exit immediately; the first instance keeps running.

7. **Explorer / taskbar restart**  
   Restart Windows Explorer (`Task Manager` → Windows Explorer → Restart) or otherwise recreate the taskbar. The tray icon should reappear automatically (handled via `RegisterWindowMessageW(L"TaskbarCreated")`).

8. **Menu exit**  
   **Файл → Выход** should fully exit the app and remove the tray icon.

## Layout

| Path | Role |
|------|------|
| `CMakeLists.txt` | Root CMake: NuGet, cppwinrt, merged WinMD, XAML passes, `makepri`, self-contained WASDK deploy, linking |
| `packages.config` | Pins **Windows App SDK**, **CppWinRT**, **WIL**, **WebView2**, and SDK build tools |
| `cmake/` | Build helpers (see `cmake/ThirdParty-winui3_cmake-LICENSE.txt`) |
| `cmake/wasdk_self_contained.cmake`, `cmake/WasdkMsixDeploy.cmake` | Self-contained Windows App SDK: manifest merge, `UndockedRegFreeWinRT`, MSIX extract + copy |
| `src/AppEntry.cpp`, `src/Startup.h` | Custom `wWinMain`, `--hidden` parsing, single-instance mutex |
| `src/TrayIcon.cpp`, `src/TrayIcon.h` | Tray icon, context menu, `TaskbarCreated`, HWND subclassing (`WM_CLOSE` / `SC_CLOSE` → hide) |
| `src/*.xaml`, `src/*.idl` | WinUI XAML and IDL for `MainWindow` |
| `src/app.rc`, `src/resource.h`, `assets/app.ico` | Application icon resources |
| `src/pch.h` | Shared precompiled header (required by the XAML compiler `PrecompiledHeaderFile` setting) |
| `src/app.manifest` | OS compatibility and DPI awareness for unpackaged WinUI |

## CI

Continuous integration uses `.github/workflows/build.yml` on `windows-latest` with MSVC and CMake.
