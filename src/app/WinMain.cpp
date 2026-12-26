// Header Files
#include <Windows.h>

// Global declaration of Window procedure callback function
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// Entry point Function
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int iCmdShow)
{
    // Variable declarations
    WNDCLASSEX myWindowClass;
    TCHAR szMyWindowClassName[] = TEXT("NEXUS_MainWindow");
    HWND hwnd = NULL;
    MSG msg = { 0 };

    // Initialize our Window Class (all 12 members cleared first)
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

    // Register the above Window class
    if (RegisterClassEx(&myWindowClass) == 0)
    {
        MessageBox(NULL, TEXT("Window class registration failed."), TEXT("NEXUS Error"), MB_ICONERROR | MB_OK);
        return 1;
    }

    // Create the Window in memory
    hwnd = CreateWindow(
        szMyWindowClassName,
        TEXT("NEXUS - System Intelligence"),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        NULL,
        NULL,
        hInstance,
        NULL);

    if (hwnd == NULL)
    {
        MessageBox(NULL, TEXT("Window creation failed."), TEXT("NEXUS Error"), MB_ICONERROR | MB_OK);
        return 1;
    }

    // Show and paint the Window
    ShowWindow(hwnd, iCmdShow);
    UpdateWindow(hwnd);

    // Message Loop (> 0 so -1 error never loops forever)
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
    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        break;
    }

    return (DefWindowProc(hwnd, iMsg, wParam, lParam));
}