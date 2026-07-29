// FoodExplorer - 布局动态状态实现

#include "ui/layout.h"
#include <algorithm>

namespace layout {

static int g_rightW = RIGHT_BASE_W;
static bool g_resizing = false;

int RightW() {
    return g_rightW;
}

void SetRightW(int w) {
    g_rightW = std::max(RIGHT_MIN_W, std::min(RIGHT_MAX_W, w));
}

float PanelScale() {
    return g_rightW / (float)RIGHT_BASE_W;
}

int Scaled(int value) {
    return (int)(value * PanelScale());
}

bool IsHoveringRightPanelEdge() {
    Vector2 mouse = GetMousePosition();
    int edgeX = ScreenW() - g_rightW;
    return (mouse.x >= edgeX - 5 && mouse.x <= edgeX + 5
         && mouse.y >= TOP_H && mouse.y <= ScreenH() - BOTTOM_H);
}

bool UpdateRightPanelResize() {
    if (g_resizing) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            int newW = ScreenW() - (int)GetMousePosition().x;
            SetRightW(newW);
            return true;
        } else {
            g_resizing = false;
        }
    } else if (IsHoveringRightPanelEdge() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        g_resizing = true;
    }
    return g_resizing;
}

} // namespace layout
