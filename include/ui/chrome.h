// FoodExplorer - 外框：顶部栏、左侧导航栏、底部状态栏
// 构成地图区域和右侧面板周围的应用框架

#pragma once
#include "raylib.h"

// 导航页面（左侧导航栏选项）
enum class NavPage {
    Home,       // 地图 + 餐厅列表
    Filter,     // 多条件筛选
    Favorites,  // 收藏夹
    Ranking,    // Top-K 排行榜
    Recommend,  // 个性化推荐
    Route,      // 一日游路线规划
    Settings,   // 设置 / 关于
    Count
};

namespace chrome {

// 自定义标题栏按钮动作
enum class TitleBarAction { None, Minimize, Maximize, Close };

// 初始化，在 fontmgr::Load() 之后调用
void Init();

// 每帧更新（处理导航按钮点击），返回当前活跃页面
NavPage Update();

// 自定义标题栏更新（拖动、最小化/最大化/关闭）
TitleBarAction UpdateTitleBar();

// 绘制自定义标题栏
void DrawTitleBar();

// 绘制顶部栏（标题 + 状态）
void DrawTop();

// 绘制左侧导航栏
void DrawLeft();

// 绘制底部状态栏（提示文本）
void DrawBottom(const char* hint);

// 获取当前活跃导航页面
NavPage CurrentPage();

// 设置顶部栏状态文本（右侧）
void SetStatus(const char* text);

// 编程方式切换页面（用于撤销/历史恢复）
void SetPage(NavPage page);

} // namespace chrome
