# FoodExplorer —— 舟山美食智能推荐与漫游规划系统

基于 C++17 + Raylib 5.5 的桌面端美食推荐应用，覆盖舟山地区 250 家真实门店，集成高德地图 API 实现地图交互、智能推荐和路径规划。

## 快速启动

### 方式一：直接运行（无需编译）

1. 下载 `FoodExplorer.exe`，确保同目录下有 `data/` 和 `resources/` 文件夹
2. 双击 `FoodExplorer.exe` 即可运行
3. 首次使用需填入自己的**高德 Web 服务 API Key**（`src/services/route_service.cpp` 第 16 行）

### 方式二：源码编译

```bash
# 环境要求：MinGW-w64 + CMake 3.16+
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
mingw32-make -j4 -C build
cd build
./FoodExplorer.exe
```

## 功能特性

- **地图交互**：高德瓦片地图、拖拽缩放、250 家门店标记
- **多维度筛选**：预算 + 辣度 + 商圈 + 分类标签
- **排行榜**：人气 / 性价比双维度 Top-K
- **收藏夹**：收藏 / 取消 / 持久化
- **操作历史**：Ctrl+Z 撤销回退
- **智能推荐**：余弦相似度内容推荐 + 22 位达人协同过滤
- **一日游规划**：多方案贪心最近邻 + 真实道路导航
- **深色 / 浅色主题**：一键切换 + 自动持久化

## 技术栈

| 层 | 技术 |
|---|------|
| 语言 | C++17 |
| 图形 | Raylib 5.5 (OpenGL 3.3) |
| 构建 | CMake + MinGW-w64 GCC 13.2 |
| 网络 | WinHTTP |
| API | 高德 Web 服务 API（路径规划） |
