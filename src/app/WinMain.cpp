// Header Files
#include <Windows.h>
#include <windowsx.h> // For GET_X_LPARAM / GET_Y_LPARAM
#include <tchar.h>// For GET_X_LPARAM / GET_Y_LPARAM
#include <stdio.h>    // For _stprintf_s
#include <TlHelp32.h> // For CreateToolhelp32Snapshot
#include <vector>     // For dynamic process list
#include <psapi.h>    // For GetProcessMemoryInfo

// Layout Constants
#define SIDEBAR_WIDTH      220
#define HEADER_HEIGHT      70
#define NAV_ITEM_HEIGHT    46
#define NAV_ITEM_COUNT     6
#define MIN_WINDOW_WIDTH   820
#define MIN_WINDOW_HEIGHT  520
#define TIMER_TELEMETRY_ID 101
#define CPU_HISTORY_COUNT  60

// Live CPU Telemetry State (Sprint 02 - Day 2)
static double    g_cpuUsagePercent = 0.0;
static ULONGLONG g_prevIdleTime = 0;
static ULONGLONG g_prevKernelTime = 0;
static ULONGLONG g_prevUserTime = 0;
static BOOL      g_hasPrevCpuSample = FALSE;
static double    g_cpuHistory[CPU_HISTORY_COUNT] = { 0 };

// Live Storage Telemetry State (Sprint 02 - Day 3)
static double g_diskUsedGB = 0.0;
static double g_diskTotalGB = 0.0;
static double g_diskFreeGB = 0.0;
static double g_diskUsedPercent = 0.0;

// Live Telemetry State (Sprint 02)
static DWORD  g_ramLoadPercent = 0;
static double g_ramUsedGB = 0.0;
static double g_ramTotalGB = 0.0;

struct ProcessItem
{
    DWORD pid;
    DWORD threads;
    double memoryMB;      // -1.0 if access denied (protected system process)
    TCHAR name[MAX_PATH];
};

static std::vector<ProcessItem> g_processes;
static int g_procScrollOffset = 0;

// Global Declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void DrawCard(HDC hdc, RECT rect, const TCHAR* title, const TCHAR* value, const TCHAR* subtext,
    COLORREF accentColor, HFONT hLabelFont, HFONT hValueFont, HFONT hSubFont);
void DrawOverviewDashboard(HDC hdc, RECT contentRect, HFONT hLabelFont, HFONT hValueFont, HFONT hSubFont);

// Application UI State
static int g_activeTab = 0;
static int g_hoveredTab = -1;
static int g_clientWidth = 0;
static int g_clientHeight = 0;
static BOOL g_trackingMouse = FALSE;

static const TCHAR* g_navItems[NAV_ITEM_COUNT] = {
    TEXT("Overview"),
    TEXT("Processes"),
    TEXT("Hardware"),
    TEXT("Plugins"),
    TEXT("Automation"),
    TEXT("Activity")
};

static const TCHAR* g_navDescriptions[NAV_ITEM_COUNT] = {
    TEXT("Real-time telemetry preview (Windows APIs connect in Sprint 02)"),
    TEXT("Running processes, PID, memory usage, and search (Sprint 02)"),
    TEXT("Processor, memory, GPU, and storage device info (Sprint 02)"),
    TEXT("Dynamic DLL plugin loader and status (Sprint 03)"),
    TEXT("Event triggers, conditions, rules, and actions (Sprint 04)"),
    TEXT("Monitoring events, plugin logs, errors, and warnings (Sprint 04)")
};

// Entry point Function
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int iCmdShow)
{
    WNDCLASSEX myWindowClass;
    TCHAR szMyWindowClassName[] = TEXT("NEXUS_MainWindow");
    HWND hwnd = NULL;
    MSG msg = { 0 };

    ZeroMemory((void*)&myWindowClass, sizeof(WNDCLASSEX));

    myWindowClass.cbSize = sizeof(WNDCLASSEX);
    myWindowClass.style = CS_HREDRAW | CS_VREDRAW;
    myWindowClass.cbClsExtra = 0;
    myWindowClass.cbWndExtra = 0;
    myWindowClass.lpfnWndProc = WndProc;
    myWindowClass.lpszClassName = szMyWindowClassName;
    myWindowClass.lpszMenuName = NULL;
    myWindowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    myWindowClass.hInstance = hInstance;
    myWindowClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    myWindowClass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    myWindowClass.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    if (RegisterClassEx(&myWindowClass) == 0)
    {
        MessageBox(NULL, TEXT("Window class registration failed."), TEXT("NEXUS Error"), MB_ICONERROR | MB_OK);
        return 1;
    }

    hwnd = CreateWindow(
        szMyWindowClassName,
        TEXT("NEXUS - System Intelligence"),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1120,
        700,
        NULL,
        NULL,
        hInstance,
        NULL);

    if (hwnd == NULL)
    {
        MessageBox(NULL, TEXT("Window creation failed."), TEXT("NEXUS Error"), MB_ICONERROR | MB_OK);
        return 1;
    }

    ShowWindow(hwnd, iCmdShow);
    UpdateWindow(hwnd);

    while (GetMessage(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return ((int)msg.wParam);
}

// Helper: Draw a single dark metric card with a thin top accent bar
void DrawCard(HDC hdc, RECT rect, const TCHAR* title, const TCHAR* value, const TCHAR* subtext,
    COLORREF accentColor, HFONT hLabelFont, HFONT hValueFont, HFONT hSubFont)
{
    HBRUSH hCardBrush = CreateSolidBrush(RGB(28, 32, 43));
    HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(48, 55, 72));

    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hCardBrush);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hBorderPen);

    RoundRect(hdc, rect.left, rect.top, rect.right, rect.bottom, 12, 12);

    HBRUSH hAccentBrush = CreateSolidBrush(accentColor);
    RECT accentRect = { rect.left + 14, rect.top + 1, rect.right - 14, rect.top + 4 };
    FillRect(hdc, &accentRect, hAccentBrush);
    DeleteObject(hAccentBrush);

    HFONT hOldFont = (HFONT)SelectObject(hdc, hLabelFont);
    SetTextColor(hdc, RGB(165, 175, 195));
    RECT titleRect = { rect.left + 18, rect.top + 16, rect.right - 18, rect.top + 40 };
    DrawText(hdc, title, -1, &titleRect, DT_LEFT | DT_SINGLELINE);

    SelectObject(hdc, hValueFont);
    SetTextColor(hdc, RGB(240, 244, 252));
    RECT valueRect = { rect.left + 18, rect.top + 44, rect.right - 18, rect.top + 88 };
    DrawText(hdc, value, -1, &valueRect, DT_LEFT | DT_SINGLELINE);

    SelectObject(hdc, hSubFont);
    SetTextColor(hdc, RGB(120, 132, 152));
    RECT subRect = { rect.left + 18, rect.bottom - 30, rect.right - 18, rect.bottom - 10 };
    DrawText(hdc, subtext, -1, &subRect, DT_LEFT | DT_SINGLELINE);

    SelectObject(hdc, hOldFont);
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hCardBrush);
    DeleteObject(hBorderPen);
}

// Helper: Draw 2x2 metric cards + bottom chart skeleton for Overview tab
void DrawOverviewDashboard(HDC hdc, RECT contentRect, HFONT hLabelFont, HFONT hValueFont, HFONT hSubFont)
{
    int gap = 18;
    int availW = contentRect.right - contentRect.left;
    if (availW < 260) return;

    int cardW = (availW - gap) / 2;
    int cardH = 122;
    int row1Top = contentRect.top;
    int row2Top = row1Top + cardH + gap;

    RECT cpuCard = { contentRect.left, row1Top, contentRect.left + cardW, row1Top + cardH };
    RECT ramCard = { contentRect.left + cardW + gap, row1Top, contentRect.right, row1Top + cardH };
    RECT gpuCard = { contentRect.left, row2Top, contentRect.left + cardW, row2Top + cardH };
    RECT storageCard = { contentRect.left + cardW + gap, row2Top, contentRect.right, row2Top + cardH };

    TCHAR ramValue[32];
    TCHAR ramSub[64];
    _stprintf_s(ramValue, TEXT("%lu %%"), g_ramLoadPercent);
    _stprintf_s(ramSub, TEXT("%.1f / %.1f GB used (live)"), g_ramUsedGB, g_ramTotalGB);

    TCHAR cpuValue[32];
    _stprintf_s(cpuValue, TEXT("%.1f %%"), g_cpuUsagePercent);
    TCHAR storageValue[32];
    TCHAR storageSub[64];
    _stprintf_s(storageValue, TEXT("%.1f %%"), g_diskUsedPercent);
    _stprintf_s(storageSub, TEXT("C:\\ %.0f / %.0f GB used (%.0f GB free)"),
        g_diskUsedGB, g_diskTotalGB, g_diskFreeGB);

    DrawCard(hdc, storageCard, TEXT("STORAGE"), storageValue, storageSub,
        RGB(251, 191, 36), hLabelFont, hValueFont, hSubFont);
    DrawCard(hdc, cpuCard, TEXT("CPU USAGE"), cpuValue, TEXT("GetSystemTimes (1s delta, live)"),
        RGB(66, 135, 245), hLabelFont, hValueFont, hSubFont);
    DrawCard(hdc, ramCard, TEXT("MEMORY"), ramValue, ramSub,
        RGB(52, 211, 153), hLabelFont, hValueFont, hSubFont);
    DrawCard(hdc, gpuCard, TEXT("GPU"), TEXT("-- %"), TEXT("Stretch goal / supported adapters"),
        RGB(167, 139, 250), hLabelFont, hValueFont, hSubFont);



    int chartTop = row2Top + cardH + gap;
    int chartBottom = contentRect.bottom - 24;
    if (chartBottom - chartTop < 120) return;

    RECT chartCard = { contentRect.left, chartTop, contentRect.right, chartBottom };

    HBRUSH hCardBrush = CreateSolidBrush(RGB(28, 32, 43));
    HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(48, 55, 72));
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hCardBrush);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hBorderPen);

    RoundRect(hdc, chartCard.left, chartCard.top, chartCard.right, chartCard.bottom, 12, 12);

    HFONT hOldFont = (HFONT)SelectObject(hdc, hLabelFont);
    SetTextColor(hdc, RGB(180, 190, 210));
    RECT chartTitleRect = { chartCard.left + 18, chartCard.top + 14, chartCard.right - 18, chartCard.top + 38 };
    DrawText(hdc, TEXT("CPU ACTIVITY HISTORY (LAST 60 SECONDS)"), -1, &chartTitleRect, DT_LEFT | DT_SINGLELINE);

    int plotLeft = chartCard.left + 20;
    int plotRight = chartCard.right - 20;
    int plotTop = chartCard.top + 46;
    int plotBottom = chartCard.bottom - 22;

    HPEN hGridPen = CreatePen(PS_SOLID, 1, RGB(42, 48, 64));
    SelectObject(hdc, hGridPen);
    for (int i = 0; i <= 4; i++)
    {
        int y = plotTop + ((plotBottom - plotTop) * i) / 4;
        MoveToEx(hdc, plotLeft, y, NULL);
        LineTo(hdc, plotRight, y);
    }

    HPEN hLinePen = CreatePen(PS_SOLID, 2, RGB(66, 135, 245));
    SelectObject(hdc, hLinePen);

    int plotW = plotRight - plotLeft;
    int plotH = plotBottom - plotTop;

    for (int i = 0; i < CPU_HISTORY_COUNT; i++)
    {
        int x = plotLeft + (plotW * i) / (CPU_HISTORY_COUNT - 1);
        int y = plotBottom - (int)((g_cpuHistory[i] / 100.0) * plotH);

        if (i == 0)
            MoveToEx(hdc, x, y, NULL);
        else
            LineTo(hdc, x, y);
    }

    SelectObject(hdc, hOldFont);
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hLinePen);
    DeleteObject(hGridPen);
    DeleteObject(hCardBrush);
    DeleteObject(hBorderPen);
}

// Helper: Convert client (x, y) into sidebar tab index (-1 if outside)
int HitTestNavTab(int mouseX, int mouseY)
{
    if (mouseX >= 0 && mouseX <= SIDEBAR_WIDTH && mouseY >= HEADER_HEIGHT)
    {
        int idx = (mouseY - HEADER_HEIGHT) / NAV_ITEM_HEIGHT;
        if (idx >= 0 && idx < NAV_ITEM_COUNT)
            return idx;
    }
    return -1;
}

// Helper: Read real physical RAM usage from Windows OS
void UpdateMemoryStats()
{
    MEMORYSTATUSEX memInfo;
    ZeroMemory(&memInfo, sizeof(MEMORYSTATUSEX));
    memInfo.dwLength = sizeof(MEMORYSTATUSEX);

    if (GlobalMemoryStatusEx(&memInfo))
    {
        const double bytesPerGB = 1024.0 * 1024.0 * 1024.0;
        g_ramLoadPercent = memInfo.dwMemoryLoad;
        g_ramTotalGB = (double)memInfo.ullTotalPhys / bytesPerGB;
        g_ramUsedGB = (double)(memInfo.ullTotalPhys - memInfo.ullAvailPhys) / bytesPerGB;
    }
}

// Helper: Convert Win32 FILETIME (2x 32-bit) into 64-bit integer
ULONGLONG FileTimeToUInt64(const FILETIME& ft)
{
    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    return uli.QuadPart;
}

// Helper: Calculate real overall CPU % from delta between two ticks
void UpdateCpuStats()
{
    FILETIME idleFt, kernelFt, userFt;
    if (!GetSystemTimes(&idleFt, &kernelFt, &userFt))
        return;

    ULONGLONG idle = FileTimeToUInt64(idleFt);
    ULONGLONG kernel = FileTimeToUInt64(kernelFt);
    ULONGLONG user = FileTimeToUInt64(userFt);

    if (g_hasPrevCpuSample)
    {
        ULONGLONG idleDiff = idle - g_prevIdleTime;
        ULONGLONG kernelDiff = kernel - g_prevKernelTime;
        ULONGLONG userDiff = user - g_prevUserTime;
        ULONGLONG totalDiff = kernelDiff + userDiff;

        if (totalDiff > 0)
        {
            double busy = (double)(totalDiff - idleDiff);
            double pct = (busy * 100.0) / (double)totalDiff;

            if (pct < 0.0)   pct = 0.0;
            if (pct > 100.0) pct = 100.0;
            g_cpuUsagePercent = pct;
        }

        // Shift rolling 60-second history left and append latest sample
        for (int i = 0; i < CPU_HISTORY_COUNT - 1; i++)
            g_cpuHistory[i] = g_cpuHistory[i + 1];

        g_cpuHistory[CPU_HISTORY_COUNT - 1] = g_cpuUsagePercent;
    }

    g_prevIdleTime = idle;
    g_prevKernelTime = kernel;
    g_prevUserTime = user;
    g_hasPrevCpuSample = TRUE;
}

// Helper: Read C:\ drive capacity and free/used space from Windows OS
void UpdateStorageStats()
{
    ULARGE_INTEGER freeBytesAvailable, totalBytes, totalFreeBytes;
    if (GetDiskFreeSpaceExW(L"C:\\", &freeBytesAvailable, &totalBytes, &totalFreeBytes))
    {
        const double bytesPerGB = 1024.0 * 1024.0 * 1024.0;
        ULONGLONG usedBytes = totalBytes.QuadPart - totalFreeBytes.QuadPart;

        g_diskTotalGB = (double)totalBytes.QuadPart / bytesPerGB;
        g_diskFreeGB = (double)freeBytesAvailable.QuadPart / bytesPerGB;
        g_diskUsedGB = (double)usedBytes / bytesPerGB;

        if (totalBytes.QuadPart > 0)
            g_diskUsedPercent = ((double)usedBytes * 100.0) / (double)totalBytes.QuadPart;
    }
}

// Helper: Snapshot all currently running processes
void UpdateProcessList()
{
    g_processes.clear();

    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE)
        return;

    PROCESSENTRY32 pe;
    ZeroMemory(&pe, sizeof(PROCESSENTRY32));
    pe.dwSize = sizeof(PROCESSENTRY32);

    if (Process32First(hSnap, &pe))
    {
        do
        {
            ProcessItem item;
            item.pid = pe.th32ProcessID;
            item.threads = pe.cntThreads;
            _tcscpy_s(item.name, pe.szExeFile);
            item.memoryMB = -1.0;
            if (item.pid != 0)
            {
                HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, item.pid);
                if (hProc != NULL)
                {
                    PROCESS_MEMORY_COUNTERS pmc;
                    ZeroMemory(&pmc, sizeof(pmc));
                    if (GetProcessMemoryInfo(hProc, &pmc, sizeof(pmc)))
                        item.memoryMB = (double)pmc.WorkingSetSize / (1024.0 * 1024.0);
                    CloseHandle(hProc);
                }
            }
            g_processes.push_back(item);
        } while (Process32Next(hSnap, &pe));
    }

    CloseHandle(hSnap);
}

// Helper: Draw running processes table for Processes tab (tab 1)
void DrawProcessesTab(HDC hdc, RECT contentRect, HFONT hLabelFont, HFONT hBodyFont)
{
    int rowH = 30;
    int colName = contentRect.left + 14;
    int colPid = contentRect.right - 330;
    int colThreads = contentRect.right - 220;
    int colMem = contentRect.right - 120;

    // Header bar
    HBRUSH hHeaderBrush = CreateSolidBrush(RGB(34, 40, 54));
    RECT headerRect = { contentRect.left, contentRect.top, contentRect.right, contentRect.top + 34 };
    FillRect(hdc, &headerRect, hHeaderBrush);
    DeleteObject(hHeaderBrush);

    HFONT hOldFont = (HFONT)SelectObject(hdc, hLabelFont);
    SetTextColor(hdc, RGB(175, 185, 205));

    RECT h1 = { colName, headerRect.top, colPid - 10, headerRect.bottom };
    RECT h2 = { colPid, headerRect.top, colThreads - 10, headerRect.bottom };
    RECT h3 = { colThreads, headerRect.top, colMem - 10, headerRect.bottom };
    RECT h4 = { colMem, headerRect.top, contentRect.right - 10, headerRect.bottom };
    DrawText(hdc, TEXT("PROCESS NAME"), -1, &h1, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawText(hdc, TEXT("PID"), -1, &h2, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawText(hdc, TEXT("THREADS"), -1, &h3, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    DrawText(hdc, TEXT("MEMORY"), -1, &h4, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    // Clamp scroll offset to valid bounds
    int y = headerRect.bottom + 4;
    int maxVisible = (contentRect.bottom - y - 24) / rowH;
    int totalCount = (int)g_processes.size();
    int maxScroll = totalCount - maxVisible;
    if (maxScroll < 0) maxScroll = 0;
    if (g_procScrollOffset > maxScroll) g_procScrollOffset = maxScroll;
    if (g_procScrollOffset < 0) g_procScrollOffset = 0;

    // Rows
    SelectObject(hdc, hBodyFont);
    int endIdx = g_procScrollOffset + maxVisible;
    if (endIdx > totalCount) endIdx = totalCount;

    for (int i = g_procScrollOffset; i < endIdx; i++)
    {
        if ((i - g_procScrollOffset) % 2 == 1)
        {
            HBRUSH hRowBrush = CreateSolidBrush(RGB(24, 28, 37));
            RECT rowRect = { contentRect.left, y, contentRect.right, y + rowH };
            FillRect(hdc, &rowRect, hRowBrush);
            DeleteObject(hRowBrush);
        }

        SetTextColor(hdc, RGB(230, 235, 245));
        RECT rName = { colName, y, colPid - 10, y + rowH };
        DrawText(hdc, g_processes[i].name, -1, &rName, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        TCHAR buf[32];
        SetTextColor(hdc, RGB(145, 160, 185));

        _stprintf_s(buf, TEXT("%lu"), g_processes[i].pid);
        RECT rPid = { colPid, y, colThreads - 10, y + rowH };
        DrawText(hdc, buf, -1, &rPid, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        _stprintf_s(buf, TEXT("%lu"), g_processes[i].threads);
        RECT rThr = { colThreads, y, colMem - 10, y + rowH };
        DrawText(hdc, buf, -1, &rThr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        if (g_processes[i].memoryMB >= 0.0)
            _stprintf_s(buf, TEXT("%.1f MB"), g_processes[i].memoryMB);
        else
            _tcscpy_s(buf, TEXT("N/A"));

        RECT rMem = { colMem, y, contentRect.right - 10, y + rowH };
        DrawText(hdc, buf, -1, &rMem, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        y += rowH;
    }

    SelectObject(hdc, hOldFont);
}

// Window procedure callback function
LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    switch (iMsg)
    {

    case WM_CREATE:
    {
        UpdateMemoryStats();
        UpdateCpuStats();     // First baseline sample (delta starts on next tick)
        UpdateStorageStats(); // Read C:\ disk space immediately
        UpdateProcessList();
        SetTimer(hwnd, TIMER_TELEMETRY_ID, 1000, NULL);
        break;
    }

    case WM_TIMER:
    {
        if (wParam == TIMER_TELEMETRY_ID)
        {
            UpdateMemoryStats();
            UpdateCpuStats();
            UpdateStorageStats();
            if (g_activeTab == 0)
            {
                InvalidateRect(hwnd, NULL, FALSE);
            }
            else if (g_activeTab == 1)
            {
                UpdateProcessList();
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        break;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_GETMINMAXINFO:
    {
        // Prevent window from shrinking below usable dashboard size
        MINMAXINFO* pMinMax = (MINMAXINFO*)lParam;
        pMinMax->ptMinTrackSize.x = MIN_WINDOW_WIDTH;
        pMinMax->ptMinTrackSize.y = MIN_WINDOW_HEIGHT;
        return 0;
    }

    case WM_SIZE:
    {
        // Track live client dimensions (LOWORD = width, HIWORD = height)
        g_clientWidth = LOWORD(lParam);
        g_clientHeight = HIWORD(lParam);
        InvalidateRect(hwnd, NULL, FALSE);
        break;
    }

    case WM_KEYDOWN:
    {
        int newTab = g_activeTab;

        if (wParam == VK_DOWN)
            newTab = (g_activeTab + 1) % NAV_ITEM_COUNT;
        else if (wParam == VK_UP)
            newTab = (g_activeTab - 1 + NAV_ITEM_COUNT) % NAV_ITEM_COUNT;
        else if (wParam >= '1' && wParam <= '6')
            newTab = (int)(wParam - '1');
        else if (wParam == VK_ESCAPE)
            PostMessage(hwnd, WM_CLOSE, 0, 0);

        if (newTab != g_activeTab)
        {
            g_activeTab = newTab;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    }

    case WM_MOUSEMOVE:
    {
        // Register once to receive WM_MOUSELEAVE when cursor exits window
        if (!g_trackingMouse)
        {
            TRACKMOUSEEVENT tme;
            tme.cbSize = sizeof(TRACKMOUSEEVENT);
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd;
            tme.dwHoverTime = 0;
            TrackMouseEvent(&tme);
            g_trackingMouse = TRUE;
        }

        int hovered = HitTestNavTab(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        if (hovered != g_hoveredTab)
        {
            g_hoveredTab = hovered;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    }

    case WM_MOUSELEAVE:
    {
        g_trackingMouse = FALSE;
        if (g_hoveredTab != -1)
        {
            g_hoveredTab = -1;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    }

    case WM_LBUTTONDOWN:
    {
        int clickedIndex = HitTestNavTab(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        if (clickedIndex != -1 && clickedIndex != g_activeTab)
        {
            g_activeTab = clickedIndex;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    }

    case WM_MOUSEWHEEL:
    {
        if (g_activeTab == 1)
        {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            g_procScrollOffset += (delta > 0) ? -3 : 3;
            if (g_procScrollOffset < 0) g_procScrollOffset = 0;
            InvalidateRect(hwnd, NULL, FALSE);
        }
        break;
    }

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        RECT clientRect;
        GetClientRect(hwnd, &clientRect);
        int width = clientRect.right - clientRect.left;
        int height = clientRect.bottom - clientRect.top;

        if (width <= 0 || height <= 0)
        {
            EndPaint(hwnd, &ps);
            break;
        }

        // Double buffering setup
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBitmap = CreateCompatibleBitmap(hdc, width, height);
        HBITMAP hOldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

        HBRUSH hBgBrush = CreateSolidBrush(RGB(18, 20, 26));
        HBRUSH hSidebarBrush = CreateSolidBrush(RGB(26, 29, 38));
        HBRUSH hActiveBrush = CreateSolidBrush(RGB(45, 95, 210));
        HBRUSH hHoverBrush = CreateSolidBrush(RGB(38, 44, 58));
        HBRUSH hBorderBrush = CreateSolidBrush(RGB(48, 54, 68));

        HFONT hTitleFont = CreateFont(26, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, TEXT("Segoe UI"));

        HFONT hNavFont = CreateFont(18, 0, 0, 0, FW_MEDIUM, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, TEXT("Segoe UI"));

        HFONT hBodyFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, TEXT("Segoe UI"));

        HFONT hCardLabelFont = CreateFont(14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, TEXT("Segoe UI"));

        HFONT hCardValueFont = CreateFont(34, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, TEXT("Segoe UI"));

        HFONT hSmallFont = CreateFont(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, TEXT("Segoe UI"));

        SetBkMode(memDC, TRANSPARENT);

        // 1. Background, sidebar & divider
        FillRect(memDC, &clientRect, hBgBrush);
        RECT sidebarRect = { 0, 0, SIDEBAR_WIDTH, clientRect.bottom };
        FillRect(memDC, &sidebarRect, hSidebarBrush);
        RECT dividerRect = { SIDEBAR_WIDTH, 0, SIDEBAR_WIDTH + 1, clientRect.bottom };
        FillRect(memDC, &dividerRect, hBorderBrush);

        // 2. NEXUS brand title
        HFONT hOldFont = (HFONT)SelectObject(memDC, hTitleFont);
        SetTextColor(memDC, RGB(235, 240, 250));
        RECT brandRect = { 24, 18, SIDEBAR_WIDTH - 10, HEADER_HEIGHT };
        DrawText(memDC, TEXT("NEXUS"), -1, &brandRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        // 3. 6 navigation items (Active / Hover / Normal)
        SelectObject(memDC, hNavFont);
        for (int i = 0; i < NAV_ITEM_COUNT; i++)
        {
            int topY = HEADER_HEIGHT + (i * NAV_ITEM_HEIGHT);
            RECT itemRect = { 12, topY + 4, SIDEBAR_WIDTH - 12, topY + NAV_ITEM_HEIGHT - 4 };

            if (i == g_activeTab)
            {
                FillRect(memDC, &itemRect, hActiveBrush);
                SetTextColor(memDC, RGB(255, 255, 255));
            }
            else if (i == g_hoveredTab)
            {
                FillRect(memDC, &itemRect, hHoverBrush);
                SetTextColor(memDC, RGB(220, 228, 242));
            }
            else
            {
                SetTextColor(memDC, RGB(170, 178, 195));
            }

            RECT textRect = { 26, topY, SIDEBAR_WIDTH - 14, topY + NAV_ITEM_HEIGHT };
            DrawText(memDC, g_navItems[i], -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }

        // 4. Live viewport footer inside sidebar (shows WM_SIZE updates)
        SelectObject(memDC, hSmallFont);
        SetTextColor(memDC, RGB(115, 126, 148));
        TCHAR sizeText[64];
        _stprintf_s(sizeText, TEXT("View: %dx%d | Keys: 1-6"), g_clientWidth, g_clientHeight);
        RECT footerRect = { 18, clientRect.bottom - 34, SIDEBAR_WIDTH - 12, clientRect.bottom - 12 };
        DrawText(memDC, sizeText, -1, &footerRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        // 5. Right panel header & description
        int contentLeft = SIDEBAR_WIDTH + 32;
        SelectObject(memDC, hTitleFont);
        SetTextColor(memDC, RGB(235, 240, 250));
        RECT headerRect = { contentLeft, 24, clientRect.right - 24, 62 };
        DrawText(memDC, g_navItems[g_activeTab], -1, &headerRect, DT_LEFT | DT_SINGLELINE);

        SelectObject(memDC, hBodyFont);
        SetTextColor(memDC, RGB(150, 160, 180));
        RECT descRect = { contentLeft, 64, clientRect.right - 24, 96 };
        DrawText(memDC, g_navDescriptions[g_activeTab], -1, &descRect, DT_LEFT | DT_SINGLELINE);

        // 6. Overview Dashboard (tab 0)
        if (g_activeTab == 0)
        {
            RECT dashboardArea = { contentLeft, 108, clientRect.right - 28, clientRect.bottom };
            DrawOverviewDashboard(memDC, dashboardArea, hCardLabelFont, hCardValueFont, hBodyFont);
        }
        else if (g_activeTab == 1)
        {
            RECT procArea = { contentLeft, 108, clientRect.right - 28, clientRect.bottom };
            DrawProcessesTab(memDC, procArea, hCardLabelFont, hBodyFont);
        }

        // Copy finished frame to screen
        BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

        // Cleanup all GDI objects
        SelectObject(memDC, hOldFont);
        DeleteObject(hBgBrush);
        DeleteObject(hSidebarBrush);
        DeleteObject(hActiveBrush);
        DeleteObject(hHoverBrush);
        DeleteObject(hBorderBrush);
        DeleteObject(hTitleFont);
        DeleteObject(hNavFont);
        DeleteObject(hBodyFont);
        DeleteObject(hCardLabelFont);
        DeleteObject(hCardValueFont);
        DeleteObject(hSmallFont);

        SelectObject(memDC, hOldBitmap);
        DeleteObject(memBitmap);
        DeleteDC(memDC);

        EndPaint(hwnd, &ps);
        break;
    }

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_TELEMETRY_ID);
        PostQuitMessage(0);
        break;

    default:
        break;
    }

    return (DefWindowProc(hwnd, iMsg, wParam, lParam));
}