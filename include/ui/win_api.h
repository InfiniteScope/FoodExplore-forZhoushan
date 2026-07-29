// FoodExplorer - Windows 窗口 API 封装
// 将 windows.h 的窗口操作隔离在单独编译单元中，避免与 raylib 函数名冲突。

#pragma once

#ifdef _WIN32

// 设置 DPI awareness，确保窗口物理像素与 raylib 逻辑尺寸一致
void WinApiSetDpiAware();

// 强制设置窗口客户区大小（物理像素）
void WinApiSetWindowSize(void* hwnd, int width, int height);

// 窗口句柄类型在调用处为 void*（来自 raylib GetWindowHandle()）
void WinApiMinimizeWindow(void* hwnd);
void WinApiMaximizeWindow(void* hwnd);
void WinApiCloseWindow(void* hwnd);
bool WinApiIsWindowMaximized(void* hwnd);

// 标题栏拖动（手动跟踪鼠标偏移，比 HTCAPTION 在无边框窗口下更灵敏）
void WinApiBeginDrag(void* hwnd);
void WinApiUpdateDrag(void* hwnd);
void WinApiEndDrag();

// 窗口边缘调整大小：direction 为 Win32 HT* 常量
#ifndef HTLEFT
#define HTLEFT        10
#define HTRIGHT       11
#define HTTOP         12
#define HTTOPLEFT     13
#define HTTOPRIGHT    14
#define HTBOTTOM      15
#define HTBOTTOMLEFT  16
#define HTBOTTOMRIGHT 17
#endif

void WinApiResizeWindow(void* hwnd, int direction);

#endif // _WIN32
