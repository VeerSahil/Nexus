// Header Files
#include <Windows.h>
#include <windowsx.h> // For GET_X_LPARAM / GET_Y_LPARAM

// Layout Constants
#define SIDEBAR_WIDTH      220
#define HEADER_HEIGHT      70
#define NAV_ITEM_HEIGHT    46
#define NAV_ITEM_COUNT     6

// Global declaration of Window procedure callback function
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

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
    TEXT("CPU, RAM, GPU, Storage, and System Overview (Live data in Sprint 02)"),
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
        1100,
        680,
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

// Window procedure callback function
LRESULT CALLBACK WndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    switch (iMsg)
    {
    case WM_LBUTTONDOWN:
    {
        int mouseX = GET_X_LPARAM(lParam);
        int mouseY = GET_Y_LPARAM(lParam);

        // Check if click happened inside the sidebar nav list
        if (mouseX >= 0 && mouseX <= SIDEBAR_WIDTH && mouseY >= HEADER_HEIGHT)
        {
            int clickedIndex = (mouseY - HEADER_HEIGHT) / NAV_ITEM_HEIGHT;
            if (clickedIndex >= 0 && clickedIndex < NAV_ITEM_COUNT && clickedIndex != g_activeTab)
            {
                g_activeTab = clickedIndex;
                // Ask Windows to repaint the window with the new active tab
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

        // Brushes (dark theme palette)
        HBRUSH hBgBrush = CreateSolidBrush(RGB(18, 20, 26));   // Main area background
        HBRUSH hSidebarBrush = CreateSolidBrush(RGB(26, 29, 38));   // Sidebar background
        HBRUSH hActiveBrush = CreateSolidBrush(RGB(45, 95, 210));  // Active tab highlight
        HBRUSH hBorderBrush = CreateSolidBrush(RGB(48, 54, 68));   // Divider line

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

        SetBkMode(hdc, TRANSPARENT);

        // 1. Fill main background
        FillRect(hdc, &clientRect, hBgBrush);

        // 2. Fill sidebar area
        RECT sidebarRect = { 0, 0, SIDEBAR_WIDTH, clientRect.bottom };
        FillRect(hdc, &sidebarRect, hSidebarBrush);

        // 3. Draw vertical divider between sidebar and main content
        RECT dividerRect = { SIDEBAR_WIDTH, 0, SIDEBAR_WIDTH + 1, clientRect.bottom };
        FillRect(hdc, &dividerRect, hBorderBrush);

        // 4. Draw NEXUS brand title in sidebar header
        HFONT hOldFont = (HFONT)SelectObject(hdc, hTitleFont);
        SetTextColor(hdc, RGB(235, 240, 250));
        RECT brandRect = { 24, 18, SIDEBAR_WIDTH - 10, HEADER_HEIGHT };
        DrawText(hdc, TEXT("NEXUS"), -1, &brandRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        // 5. Draw 6 navigation tabs
        SelectObject(hdc, hNavFont);
        for (int i = 0; i < NAV_ITEM_COUNT; i++)
        {
            int topY = HEADER_HEIGHT + (i * NAV_ITEM_HEIGHT);
            RECT itemRect = { 12, topY + 4, SIDEBAR_WIDTH - 12, topY + NAV_ITEM_HEIGHT - 4 };

            if (i == g_activeTab)
            {
                FillRect(hdc, &itemRect, hActiveBrush);
                SetTextColor(hdc, RGB(255, 255, 255));
            }
            else
            {
                SetTextColor(hdc, RGB(170, 178, 195));
            }

            RECT textRect = { 26, topY, SIDEBAR_WIDTH - 14, topY + NAV_ITEM_HEIGHT };
            DrawText(hdc, g_navItems[i], -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }

        // 6. Draw active module header & placeholder description on right panel
        int contentLeft = SIDEBAR_WIDTH + 32;
        SelectObject(hdc, hTitleFont);
        SetTextColor(hdc, RGB(235, 240, 250));
        RECT headerRect = { contentLeft, 24, clientRect.right - 24, 70 };
        DrawText(hdc, g_navItems[g_activeTab], -1, &headerRect, DT_LEFT | DT_SINGLELINE);

        SelectObject(hdc, hBodyFont);
        SetTextColor(hdc, RGB(165, 175, 195));
        RECT descRect = { contentLeft, 76, clientRect.right - 24, 140 };
        DrawText(hdc, g_navDescriptions[g_activeTab], -1, &descRect, DT_LEFT | DT_WORDBREAK);

        // Clean up GDI objects (prevents memory leaks!)
        SelectObject(hdc, hOldFont);
        DeleteObject(hBgBrush);
        DeleteObject(hSidebarBrush);
        DeleteObject(hActiveBrush);
        DeleteObject(hBorderBrush);
        DeleteObject(hTitleFont);
        DeleteObject(hNavFont);
        DeleteObject(hBodyFont);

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