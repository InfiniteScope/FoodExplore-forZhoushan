// FoodExplorer - Windows 窗口 API 封装实现

#include "ui/win_api.h"

#ifdef _WIN32
#include <windows.h>

void WinApiSetDpiAware() {
    // 优先尝试 per-monitor V2（Win10 1703+），失败则回退到系统 DPI aware
    HMODULE user32 = GetModuleHandleA("user32.dll");
    if (user32) {
        typedef BOOL (WINAPI *SetProcessDpiAwarenessContextProc)(HANDLE);
        SetProcessDpiAwarenessContextProc procContext =
            (SetProcessDpiAwarenessContextProc)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
        if (procContext) {
            // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 = -4
            if (procContext((HANDLE)(intptr_t)-4)) return;
            // DPI_AWARENESS_CONTEXT_SYSTEM_AWARE = -2
            if (procContext((HANDLE)(intptr_t)-2)) return;
        }
    }

    HMODULE shcore = LoadLibraryA("shcore.dll");
    if (shcore) {
        typedef HRESULT (WINAPI *SetProcessDpiAwarenessProc)(int);
        SetProcessDpiAwarenessProc procAwareness =
            (SetProcessDpiAwarenessProc)GetProcAddress(shcore, "SetProcessDpiAwareness");
        if (procAwareness) {
            // PROCESS_SYSTEM_DPI_AWARE = 1
            if (SUCCEEDED(procAwareness(1))) return;
        }
    }

    SetProcessDPIAware();
}

void WinApiSetWindowSize(void* hwnd, int width, int height) {
    HWND h = (HWND)hwnd;
    RECT rc = { 0, 0, width, height };
    AdjustWindowRect(&rc, 0, FALSE);
    SetWindowPos(h, NULL, 0, 0, rc.right - rc.left, rc.bottom - rc.top,
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

void WinApiMinimizeWindow(void* hwnd) {
    ShowWindow((HWND)hwnd, SW_MINIMIZE);
}

void WinApiMaximizeWindow(void* hwnd) {
    HWND h = (HWND)hwnd;
    if (IsZoomed(h)) ShowWindow(h, SW_RESTORE);
    else ShowWindow(h, SW_MAXIMIZE);
}

void WinApiCloseWindow(void* hwnd) {
    PostMessage((HWND)hwnd, WM_CLOSE, 0, 0);
}

bool WinApiIsWindowMaximized(void* hwnd) {
    return IsZoomed((HWND)hwnd) != 0;
}

static bool g_dragging = false;
static POINT g_dragStartCursor = {0, 0};
static POINT g_dragStartWindow = {0, 0};

void WinApiBeginDrag(void* hwnd) {
    g_dragging = true;
    GetCursorPos(&g_dragStartCursor);
    RECT rc;
    GetWindowRect((HWND)hwnd, &rc);
    g_dragStartWindow.x = rc.left;
    g_dragStartWindow.y = rc.top;
}

void WinApiUpdateDrag(void* hwnd) {
    if (!g_dragging) return;
    POINT cursor;
    GetCursorPos(&cursor);
    int dx = cursor.x - g_dragStartCursor.x;
    int dy = cursor.y - g_dragStartCursor.y;
    SetWindowPos((HWND)hwnd, NULL,
                 g_dragStartWindow.x + dx,
                 g_dragStartWindow.y + dy,
                 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void WinApiEndDrag() {
    g_dragging = false;
}

void WinApiResizeWindow(void* hwnd, int direction) {
    // 将 Win32 HT* 方向映射到 SC_SIZE 的 WMSZ_* 参数
    int wmsz = 0;
    switch (direction) {
        case HTLEFT:        wmsz = WMSZ_LEFT;        break;
        case HTRIGHT:       wmsz = WMSZ_RIGHT;       break;
        case HTTOP:         wmsz = WMSZ_TOP;         break;
        case HTTOPLEFT:     wmsz = WMSZ_TOPLEFT;     break;
        case HTTOPRIGHT:    wmsz = WMSZ_TOPRIGHT;    break;
        case HTBOTTOM:      wmsz = WMSZ_BOTTOM;      break;
        case HTBOTTOMLEFT:  wmsz = WMSZ_BOTTOMLEFT;  break;
        case HTBOTTOMRIGHT: wmsz = WMSZ_BOTTOMRIGHT; break;
    }
    ReleaseCapture();
    SendMessage((HWND)hwnd, WM_SYSCOMMAND, SC_SIZE | wmsz, 0);
}

#endif // _WIN32
