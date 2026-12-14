#include "platform.h"
#include "surface.h"
#include <string.h>

static int same_rect(const RECT *left, const volatile RECT *right)
{
    return left->left == right->left && left->top == right->top
        && left->right == right->right && left->bottom == right->bottom;
}

int main(void)
{
    const char *class_name = "IgnitionWindowProcedureContract";
    WNDCLASSA window_class;
    HINSTANCE instance = GetModuleHandleA(0);
    HWND window;
    RECT expected;
    char title[32];

    memset(&window_class, 0, sizeof(window_class));
    window_class.lpfnWndProc = Game_WindowProc;
    window_class.hInstance = instance;
    window_class.lpszClassName = class_name;
    if (!RegisterClassA(&window_class))
        ExitProcess(11);

    g_nativeIsChangingDisplayMode = 1;
    g_nativeInitialized = 0;
    g_nativeFullscreen = 0;
    g_nativeCursor = LoadCursorA(0, MAKEINTRESOURCEA(32512));
    window = CreateWindowExA(0, class_name, "Callback fixture", WS_POPUP,
                             80, 45, 284, 197, 0, 0, instance, 0);
    if (!window)
        ExitProcess(12);

    if (!GetClientRect(window, &expected)
            || !ClientToScreen(window, (LPPOINT)&expected.left)
            || !ClientToScreen(window, (LPPOINT)&expected.right))
        ExitProcess(13);
    SendMessageA(window, WM_MOVE, 0, 0);
    if (!same_rect(&expected, &g_nativeWindowRect))
        ExitProcess(14);
    SendMessageA(window, WM_ACTIVATEAPP, (WPARAM)-1, 0);
    if (g_nativeIsAppActive != -1)
        ExitProcess(15);

    g_nativeFullscreen = 2;
    SetRect(&expected, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
    SendMessageA(window, WM_SIZE, 0, 0);
    if (!same_rect(&expected, &g_nativeWindowRect))
        ExitProcess(42);
    if (SendMessageA(window, WM_SETCURSOR, (WPARAM)window, HTCLIENT) != 1
            || SendMessageA(window, WM_KEYDOWN, VK_RETURN, 0) != 0)
        ExitProcess(16);
    if (SendMessageA(window, WM_GETTEXT, sizeof(title), (LPARAM)title) != 16
            || strcmp(title, "Callback fixture") != 0)
        ExitProcess(17);
    SendMessageA(window, WM_SYSKEYUP, VK_RETURN, 0);
    if (g_nativeFullscreen != 2)
        ExitProcess(18);

    if (!DestroyWindow(window) || !UnregisterClassA(class_name, instance))
        ExitProcess(19);
    return 0;
}
