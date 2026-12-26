// Header Files
#include <Windows.h>
#include <windowsx.h> // For GET_X_LPARAM / GET_Y_LPARAM

// Layout Constants
#define SIDEBAR_WIDTH      220
#define HEADER_HEIGHT      70
#define NAV_ITEM_HEIGHT    46
#define NAV_ITEM_COUNT     6

// Global Declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void DrawCard(HDC hdc, RECT rect, const TCHAR* title, const TCHAR* value, const TCHAR* subtext,
    COLORREF accentColor, HFONT hLabelFont, HFONT hValueFont, HFONT hSubFont);
void DrawOverviewDashboard(HDC hdc, RECT contentRect, HFONT hLabelFont, HFONT hValueFont, HFONT hSubFont);

// Navigation State (6 NEXUS modules from blueprint)
static int g_activeTab = 0;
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

    // Rounded card body
    RoundRect(hdc, rect.left, rect.top, rect.right, rect.bottom, 12, 12);

    // Top accent strip inside the card
    HBRUSH hAccentBrush = CreateSolidBrush(accentColor);
    RECT accentRect = { rect.left + 14, rect.top + 1, rect.right - 14, rect.top + 4 };
    FillRect(hdc, &accentRect, hAccentBrush);
    DeleteObject(hAccentBrush);

    // Card title
    HFONT hOldFont = (HFONT)SelectObject(hdc, hLabelFont);
    SetTextColor(hdc, RGB(165, 175, 195));
    RECT titleRect = { rect.left + 18, rect.top + 16, rect.right - 18, rect.top + 40 };
    DrawText(hdc, title, -1, &titleRect, DT_LEFT | DT_SINGLELINE);

    // Big placeholder value
    SelectObject(hdc, hValueFont);
    SetTextColor(hdc, RGB(240, 244, 252));
    RECT valueRect = { rect.left + 18, rect.top + 44, rect.right - 18, rect.top + 88 };
    DrawText(hdc, value, -1, &valueRect, DT_LEFT | DT_SINGLELINE);

    // Subtext
    SelectObject(hdc, hSubFont);
    SetTextColor(hdc, RGB(120, 132, 152));
    RECT subRect = { rect.left + 18, rect.bottom - 30, rect.right - 18, rect.bottom - 10 };
    DrawText(hdc, subtext, -1, &subRect, DT_LEFT | DT_SINGLELINE);

    // Restore & clean up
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

    // 4 Blueprint Metric Cards (placeholder values until Sprint 02 APIs)
    RECT cpuCard = { contentRect.left, row1Top, contentRect.left + cardW, row1Top + cardH };
    RECT ramCard = { contentRect.left + cardW + gap, row1Top, contentRect.right, row1Top + cardH };
    RECT gpuCard = { contentRect.left, row2Top, contentRect.left + cardW, row2Top + cardH };
    RECT storageCard = { contentRect.left + cardW + gap, row2Top, contentRect.right, row2Top + cardH };

    DrawCard(hdc, cpuCard, TEXT("CPU USAGE"), TEXT("-- %"), TEXT("Awaiting Sprint 02 live sampler"),
        RGB(66, 135, 245), hLabelFont, hValueFont, hSubFont);
    DrawCard(hdc, ramCard, TEXT("MEMORY"), TEXT("-- GB"), TEXT("GlobalMemoryStatusEx pending"),
        RGB(52, 211, 153), hLabelFont, hValueFont, hSubFont);
    DrawCard(hdc, gpuCard, TEXT("GPU"), TEXT("-- %"), TEXT("Stretch goal / supported adapters"),
        RGB(167, 139, 250), hLabelFont, hValueFont, hSubFont);
    DrawCard(hdc, storageCard, TEXT("STORAGE"), TEXT("-- GB"), TEXT("Disk capacity monitor pending"),
        RGB(251, 191, 36), hLabelFont, hValueFont, hSubFont);

    // Bottom Activity Chart Skeleton Card
    int chartTop = row2Top + cardH + gap;
    int chartBottom = contentRect.bottom - 24;
    if (chartBottom - chartTop < 120) return;

    RECT chartCard = { contentRect.left, chartTop, contentRect.right, chartBottom };

    HBRUSH hCardBrush = CreateSolidBrush(RGB(28, 32, 43));
    HPEN hBorderPen = CreatePen(PS_SOLID, 1, RGB(48, 55, 72));
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hCardBrush);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hBorderPen);

    RoundRect(hdc, chartCard.left, chartCard.top, chartCard.right, chartCard.bottom, 12, 12);

    // Chart title
    HFONT hOldFont = (HFONT)SelectObject(hdc, hLabelFont);
    SetTextColor(hdc, RGB(180, 190, 210));
    RECT chartTitleRect = { chartCard.left + 18, chartCard.top + 14, chartCard.right - 18, chartCard.top + 38 };
    DrawText(hdc, TEXT("CPU ACTIVITY HISTORY (PREVIEW)"), -1, &chartTitleRect, DT_LEFT | DT_SINGLELINE);

    // Subtle horizontal grid lines inside chart plot area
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

    // Flat baseline line (shows chart wiring before live samples arrive)
    HPEN hLinePen = CreatePen(PS_SOLID, 2, RGB(66, 135, 245));
    SelectObject(hdc, hLinePen);
    int midY = plotBottom - (plotBottom - plotTop) / 6;
    MoveToEx(hdc, plotLeft, midY, NULL);
    LineTo(hdc, plotRight, midY);

    SelectObject(hdc, hOldFont);
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hLinePen);
    DeleteObject(hGridPen);
    DeleteObject(hCardBrush);
    DeleteObject(hBorderPen);
}

// Window procedure callback function
LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    switch (iMsg)
    {
    case WM_ERASEBKGND:
        // Skip default erase because WM_PAINT redraws the entire frame off-screen
        return 1;

    case WM_LBUTTONDOWN:
    {
        int mouseX = GET_X_LPARAM(lParam);
        int mouseY = GET_Y_LPARAM(lParam);

        if (mouseX >= 0 && mouseX <= SIDEBAR_WIDTH && mouseY >= HEADER_HEIGHT)
        {
            int clickedIndex = (mouseY - HEADER_HEIGHT) / NAV_ITEM_HEIGHT;
            if (clickedIndex >= 0 && clickedIndex < NAV_ITEM_COUNT && clickedIndex != g_activeTab)
            {
                g_activeTab = clickedIndex;
                InvalidateRect(hwnd, NULL, FALSE);
            }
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

        // === Double Buffering Setup ===
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBitmap = CreateCompatibleBitmap(hdc, width, height);
        HBITMAP hOldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);

        // Brushes
        HBRUSH hBgBrush = CreateSolidBrush(RGB(18, 20, 26));
        HBRUSH hSidebarBrush = CreateSolidBrush(RGB(26, 29, 38));
        HBRUSH hActiveBrush = CreateSolidBrush(RGB(45, 95, 210));
        HBRUSH hBorderBrush = CreateSolidBrush(RGB(48, 54, 68));

        // Fonts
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

        // 3. 6 navigation items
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
            else
            {
                SetTextColor(memDC, RGB(170, 178, 195));
            }

            RECT textRect = { 26, topY, SIDEBAR_WIDTH - 14, topY + NAV_ITEM_HEIGHT };
            DrawText(memDC, g_navItems[i], -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }

        // 4. Right panel header & description
        int contentLeft = SIDEBAR_WIDTH + 32;
        SelectObject(memDC, hTitleFont);
        SetTextColor(memDC, RGB(235, 240, 250));
        RECT headerRect = { contentLeft, 24, clientRect.right - 24, 62 };
        DrawText(memDC, g_navItems[g_activeTab], -1, &headerRect, DT_LEFT | DT_SINGLELINE);

        SelectObject(memDC, hBodyFont);
        SetTextColor(memDC, RGB(150, 160, 180));
        RECT descRect = { contentLeft, 64, clientRect.right - 24, 96 };
        DrawText(memDC, g_navDescriptions[g_activeTab], -1, &descRect, DT_LEFT | DT_SINGLELINE);

        // 5. Render Overview Dashboard when tab 0 is active
        if (g_activeTab == 0)
        {
            RECT dashboardArea = { contentLeft, 108, clientRect.right - 28, clientRect.bottom };
            DrawOverviewDashboard(memDC, dashboardArea, hCardLabelFont, hCardValueFont, hBodyFont);
        }

        // === Copy finished off-screen frame to real screen in one shot ===
        BitBlt(hdc, 0, 0, width, height, memDC, 0, 0, SRCCOPY);

        // Clean up all GDI objects
        SelectObject(memDC, hOldFont);
        DeleteObject(hBgBrush);
        DeleteObject(hSidebarBrush);
        DeleteObject(hActiveBrush);
        DeleteObject(hBorderBrush);
        DeleteObject(hTitleFont);
        DeleteObject(hNavFont);
        DeleteObject(hBodyFont);
        DeleteObject(hCardLabelFont);
        DeleteObject(hCardValueFont);

        SelectObject(memDC, hOldBitmap);
        DeleteObject(memBitmap);
        DeleteDC(memDC);

        EndPaint(hwnd, &ps);
        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        break;
    }

    return (DefWindowProc(hwnd, iMsg, wParam, lParam));
}