# NEXUS - Daily Changes & Technical Learnings

## Sprint 01 - Win32 Foundation

### Day 1 - Environment & Repo Setup
**Changes:**
- Initialized Git repository on `main` branch and connected remote (`VeerSahil/NEXUS`).
- Created minimal folder structure: `docs/`, `sprints/`, `tests/`, plus `README.md` and `.gitignore`.
- Created `sprints/SPRINT-01.md` to track sprint progress.

**Concepts Learned:**
- `.gitignore` keeps compiled binaries (`.exe`, `.obj`, `.pdb`) and Visual Studio user cache (`.vs/`, `*.user`) out of Git.
- Only add source files when their responsibility is actually needed.

---

### Day 2 & 3 - Win32 Entry Point & First Window
**Changes:**
- Created x64 Unicode C++17 Empty Project in Visual Studio with `/SUBSYSTEM:WINDOWS` and Per Monitor High DPI Awareness.
- Added `src/app/WinMain.cpp` using `WinMain`, `WNDCLASSEX`, `ZeroMemory`, `RegisterClassEx`, `CreateWindow`, `ShowWindow`, `UpdateWindow`, message loop, and `WndProc`.
- Added safety checks: `RegisterClassEx(...) == 0`, `hwnd == NULL`, and `while (GetMessage(&msg, NULL, 0, 0) > 0)`.

**Concepts Learned:**
- `WNDCLASSEX` is a struct (window blueprint), so it is cleared with `ZeroMemory`; `HWND` is a handle, so it is initialized to `NULL`.
- `GetMessage()` sleeps at ~0% CPU when the queue is empty and returns `> 0` for normal messages, `0` for `WM_QUIT`, and `-1` on error.
- `TranslateMessage()` only converts keyboard virtual-key messages (`WM_KEYDOWN`) into character messages (`WM_CHAR`); mouse clicks bypass it.
- Missing `PostQuitMessage(0)` inside `WM_DESTROY` closes the window visually but keeps `NEXUS.exe` running in the background.

---

### Day 4 - Dark Sidebar & 6-Tab Navigation
**Changes:**
- Implemented custom GDI dark sidebar with `NEXUS` header and 6 clickable tabs: Overview, Processes, Hardware, Plugins, Automation, Activity.
- Added `WM_LBUTTONDOWN` hit-testing using `GET_X_LPARAM` / `GET_Y_LPARAM` to switch `g_activeTab` and trigger `InvalidateRect()`.
- Displayed active tab title and module description on the right panel.

**Concepts Learned:**
- `WM_PAINT` receives a drawing surface (`HDC`) via `BeginPaint()` and releases it via `EndPaint()`.
- `InvalidateRect()` asks Windows to queue a repaint instead of drawing directly inside click handlers.

---

### Day 5 - GDI Dashboard Cards & Double Buffering
**Changes:**
- Added `DrawCard()` and `DrawOverviewDashboard()` helper functions to keep `WndProc()` clean.
- Built 2x2 responsive metric cards (`CPU USAGE`, `MEMORY`, `GPU`, `STORAGE`) with rounded corners and top accent bars.
- Added `CPU ACTIVITY HISTORY (PREVIEW)` chart skeleton with horizontal grid lines and baseline.
- Added off-screen double buffering and `WM_ERASEBKGND` handling.

**Concepts Learned:**
- **Double Buffering (Zero Flicker):**
  Agar seedha screen (`hdc`) pe background -> sidebar -> cards -> text draw karoge, toh resize karte waqt beech ke steps dikh jaate hain (flickering). Solution:
  1. `CreateCompatibleDC(hdc)` -> memory mein ek invisible canvas (`memDC`) banao.
  2. `CreateCompatibleBitmap(hdc, width, height)` -> us canvas ko window ke size ka surface do.
  3. Saari drawing `memDC` pe karo.
  4. End mein `BitBlt(...)` se ek hi shot mein poora finished frame screen (`hdc`) pe copy kar do.
- **`WM_ERASEBKGND` mein `return 1;`:**
  By default Windows `WM_PAINT` se pehle window ko background color se saaf karta hai — double buffering ke baad bhi isse halka flicker aa sakta hai. Kyunki hum `memDC` mein poora background khud paint kar rahe hain, `return 1;` Windows ko bolta hai ki pehle erase mat karo.
- **GDI Object Rule (`SelectObject` -> draw -> restore -> `DeleteObject`):**
  Har `CreatePen`, `CreateSolidBrush`, `CreateFont`, aur `CreateCompatibleBitmap` ek OS handle leta hai. Use ke baad purana object wapas `SelectObject` se restore karna aur naya `DeleteObject` se free karna zaroori hai, warna Task Manager mein GDI objects badhte jaayenge (memory leak).
---

### Day 6 - WM_SIZE, Min Window Size, Keyboard & Mouse Hover
**Changes:**
- Added `HitTestNavTab()` helper to reuse sidebar hit-testing across `WM_MOUSEMOVE` and `WM_LBUTTONDOWN`.
- Added `WM_GETMINMAXINFO` to lock minimum window size at `820x520`.
- Added `WM_SIZE` handling to track live client width/height and show `View: WxH` in the sidebar footer.
- Added `WM_KEYDOWN` support for `VK_UP`, `VK_DOWN`, number keys `1`-`6`, and `VK_ESCAPE` to close.
- Added `WM_MOUSEMOVE` + `WM_MOUSELEAVE` (`TrackMouseEvent`) for subtle sidebar hover highlighting.
- Replaced `<stdio.h>` with `<tchar.h>` to resolve `_stprintf_s` undefined error under Unicode builds.

**Concepts Learned:**
- `WM_GETMINMAXINFO` lets an app clamp `ptMinTrackSize` so users cannot shrink the window into a broken layout.
- `WM_SIZE` is a non-queued message delivering client width (`LOWORD(lParam)`) and height (`HIWORD(lParam)`).
- Only call `InvalidateRect()` on hover/tab state changes so moving the mouse pixel-by-pixel does not waste CPU.
- `TrackMouseEvent(TME_LEAVE)` is required so Windows notifies the window when the cursor leaves its client area.
---

### Day 7 - Sprint 01 Review & Milestone
**Completed:**
- Native x64 Unicode C++17 Win32 project configured and building with zero warnings/errors.
- Responsive dark-themed UI with left sidebar, 6-tab navigation, and Overview 2x2 metric cards + chart preview.
- Double-buffered GDI rendering (`CreateCompatibleDC` / `CreateCompatibleBitmap` / `BitBlt`) with `WM_ERASEBKGND` returning `1`.
- Keyboard navigation (`WM_KEYDOWN`: `1`-`6`, `VK_UP`/`VK_DOWN`, `VK_ESCAPE`), hover tracking (`TrackMouseEvent`), `WM_SIZE` live readout, and `WM_GETMINMAXINFO` (`820x520`).

**Interview Recap (Key Win32 Questions):**
- Why `GetMessage(...) > 0` instead of `while (GetMessage(...))`? Error returns `-1`, which would cause an infinite loop.
- Why `PostQuitMessage(0)` in `WM_DESTROY`? Otherwise window closes visually while the process stays stuck in Task Manager.
- Why `SelectObject` restore + `DeleteObject`? Prevents GDI handle leaks.
---

## Sprint 02 - Live System Telemetry

### Day 1 - Live RAM Monitoring (GlobalMemoryStatusEx + WM_TIMER)
**Changes:**
- Added `UpdateMemoryStats()` using `MEMORYSTATUSEX` and `GlobalMemoryStatusEx()`.
- Started a 1-second non-blocking timer (`SetTimer`) in `WM_CREATE` and cleaned it up (`KillTimer`) in `WM_DESTROY`.
- Updated the `MEMORY` card on the Overview tab to display live RAM percentage and used/total GB.
- Repainted only when `g_activeTab == 0` inside `WM_TIMER` to avoid unnecessary redraws.

**Concepts Learned:**
- `MEMORYSTATUSEX.dwLength` must be set to `sizeof(MEMORYSTATUSEX)` before calling `GlobalMemoryStatusEx()`, similar to `WNDCLASSEX.cbSize`.
- `GlobalMemoryStatusEx()` reports **overall system physical RAM** from the Windows kernel Memory Manager (OS + Visual Studio + browsers + background services), not just `NEXUS.exe` memory usage.
  - `ullTotalPhys`: Usable physical RAM (slightly below installed hardware RAM due to iGPU/hardware reserved memory).
  - `ullAvailPhys`: Free/immediately available physical RAM.
  - `ullTotalPhys - ullAvailPhys`: Actively used physical RAM.
  - `dwMemoryLoad`: Rounded overall RAM usage percentage.
- Never use `Sleep()` on the UI thread; use `WM_TIMER` so the message loop stays responsive.
- Always pair `SetTimer()` with `KillTimer()` on window destruction.
### Day 2 - Live CPU Monitoring (GetSystemTimes + Scrolling Chart)
**Changes:**
- Added `FileTimeToUInt64()` and `UpdateCpuStats()` using `GetSystemTimes()`.
- Stored previous CPU tick values to compute delta-based overall CPU utilization (`0%`–`100%`).
- Added a fixed 60-sample rolling history array (`g_cpuHistory`) with no dynamic allocations.
- Updated `CPU USAGE` card to display live CPU percentage and replaced the flat preview line with a live scrolling 60-second GDI line graph.

**Concepts Learned:**
- Unlike `GlobalMemoryStatusEx()` (instant snapshot), `GetSystemTimes()` returns cumulative 100-ns counters since boot, so CPU % requires comparing deltas across two ticks.
- On Windows, `kernelTime` includes `idleTime`, so `busy = (kernelDiff + userDiff) - idleDiff`.
- `FILETIME` splits a 64-bit counter into `dwLowDateTime` and `dwHighDateTime`; convert via `ULARGE_INTEGER` before doing subtraction.
### Day 3 - Live Storage Monitoring (GetDiskFreeSpaceExW)
**Changes:**
- Added `UpdateStorageStats()` using `GetDiskFreeSpaceExW(L"C:\\", ...)`.
- Tracked total, free, used GB, and used percentage for the `C:\` drive.
- Connected `UpdateStorageStats()` in `WM_CREATE` and `WM_TIMER`, and updated the `STORAGE` card on the Overview tab.

**Concepts Learned:**
- `GetDiskFreeSpaceExW()` populates three `ULARGE_INTEGER` values: caller-available free bytes, total bytes, and total free bytes.
- Converting bytes by dividing by `1024^3` (GiB) matches the GB numbers displayed in Windows File Explorer.
### Day 4 - Live Processes Tab (CreateToolhelp32Snapshot)
**Changes:**
- Added `<TlHelp32.h>` and `<vector>` with `struct ProcessItem` (`pid`, `threads`, `name`).
- Added `UpdateProcessList()` using `CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)`, `Process32First()`, and `Process32Next()`.
- Added `DrawProcessesTab()` to render running processes in a clean tabular layout on tab 1.
- Updated `WM_CREATE`, `WM_TIMER`, and `WM_PAINT` so the process list updates every second only while the `Processes` tab is active.

**Concepts Learned:**
- `PROCESSENTRY32.dwSize` must be initialized to `sizeof(PROCESSENTRY32)` before calling `Process32First()`.
- Always call `CloseHandle(hSnap)` after iterating a Toolhelp32 snapshot to avoid handle leaks.
- Polling `UpdateProcessList()` only when `g_activeTab == 1` keeps CPU overhead low while viewing other tabs.
### Day 5 - Per-Process RAM Usage (GetProcessMemoryInfo)
**Changes:**
- Added `<psapi.h>` and linked `psapi.lib` via `#pragma comment`.
- Extended `ProcessItem` with `memoryMB` (`-1.0` when access is denied).
- Updated `UpdateProcessList()` to open each non-zero PID with `OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, ...)` and read `WorkingSetSize` via `GetProcessMemoryInfo()` (with `pmc.cb = sizeof(pmc)`).
- Added the `MEMORY` column in `DrawProcessesTab()`, showing MB usage or `N/A` for protected processes.

**Concepts Learned:**
- Protected system processes deny `OpenProcess()`, so always guard against `NULL` handles and call `CloseHandle()` for every valid handle.
- `PROCESS_MEMORY_COUNTERS.cb` should be set to `sizeof(pmc)` before calling `GetProcessMemoryInfo()`.
- `WorkingSetSize` returns bytes; dividing by `1024 * 1024` gives MB.
## Sprint 03 - COM Interfaces, Aggregation & Dynamic Plugin Loader

### Day 1 - COM Plugin Interface Contract
**Changes:**
- Created `src/common/NexusPlugin.h` with `INexusPlugin` and `IPluginMetrics` inheriting from `IUnknown`.
- Added freshly generated `CLSID_NexusPlugin`, `IID_INexusPlugin`, and `IID_IPluginMetrics`.
- Defined `PFN_CREATE_NEXUS_PLUGIN` factory signature with `pUnkOuter` support for COM aggregation.

**Concepts Learned:**
- `#pragma once` is a compile-time header guard (prevents duplicate includes), distinct from `#pragma comment(lib, ...)` which handles implicit linking.
- Pure virtual `IUnknown`-derived classes with `__stdcall` create a strict binary contract shared between EXE and DLL.
### Day 2 - COM Aggregation Plugin DLL (`SystemInfoPlugin.dll`)
**Changes:**
- Created `SystemInfoPlugin` DLL project with `SystemInfoPlugin.cpp` and `SystemInfoPlugin.def`.
- Implemented inner object `CPluginMetrics` with delegating and non-delegating `IUnknown` (`INoAggregationIUnknown`).
- Implemented outer object `CNexusPlugin` aggregating `CPluginMetrics` and forwarding `IID_IPluginMetrics` in `QueryInterface()`.
- Exported `CreateNexusPlugin` factory function.

**Concepts Learned:**
- COM Aggregation lets an outer object expose an inner object's interface directly via `QueryInterface()` while delegating `AddRef`/`Release` back to the outer object.
- Using a `.def` file exports `CreateNexusPlugin` with a clean unmangled name for `GetProcAddress()`.
### Day 2 - COM Aggregation Plugin DLL (`SystemInfoPlugin.dll`)
**Changes:**
- Created `SystemInfoPlugin` DLL project with `SystemInfoPlugin.cpp` and `SystemInfoPlugin.def`.
- Implemented inner object `CPluginMetrics` with delegating and non-delegating `IUnknown` (`INoAggregationIUnknown`).
- Implemented outer object `CNexusPlugin` aggregating `CPluginMetrics` and forwarding `IID_IPluginMetrics` in `QueryInterface()`.
- Exported `CreateNexusPlugin` factory function and built `SystemInfoPlugin.dll` alongside `Nexus.exe`.

**Concepts Learned:**
- COM Aggregation lets an outer object expose an inner object's interface directly via `QueryInterface()` while delegating `AddRef`/`Release` back to the outer object.
- Using a `.def` file exports `CreateNexusPlugin` with a clean unmangled name for `GetProcAddress()`.