// FoodExplorer - 中文字体管理器实现
// 加载 SimHei TTF 字体，码位集合覆盖项目 UI + 数据所有字符。
// 码位从源文件和数据文件自动提取，确保所有硬编码中文字符都能正确渲染，
// 无需手动维护码位列表。

#include "ui/font_manager.h"
#include "raylib.h"
#include <vector>
#include <string>
#include <fstream>
#include <algorithm>
#include <filesystem>

namespace fontmgr {

static Font g_font = { 0 };
static Font g_iconFont = { 0 };
static bool g_loaded = false;
static bool g_iconLoaded = false;
static float g_fontScale = 1.15f;

// 字号基准系数：新默认 1.0 等于旧 1.3 的实际大小
static constexpr float kFontBaseMul = 1.30f;

static void LoadScale() {
    FILE* f = fopen("data/settings.txt", "r");
    if (f) {
        char line[64];
        while (fgets(line, sizeof(line), f)) {
            float scale;
            if (sscanf(line, "font_scale=%f", &scale) == 1) {
                // 旧设置值基于旧基准，转换到新基准
                scale = scale / kFontBaseMul;
                if (scale >= 0.7f && scale <= 1.5f) {
                    g_fontScale = scale;
                }
            }
        }
        fclose(f);
    }
}

static void SaveScale() {
    // 简单覆盖写入，只保存 font_scale 一项
    FILE* f = fopen("data/settings.txt", "w");
    if (f) {
        fprintf(f, "font_scale=%.2f\n", g_fontScale);
        fclose(f);
    }
}

// 可能出现在格式化/动态字符串中但不在源文件里逐字出现的额外字符
static const char* kExtraStrings[] = {
    "%.1f", "¥%.0f", "#%d", "%zu", "%d",
    "评分 ", "性价比 ", "相似度 ",
    "分", "家门店", "道菜", "分钟", "共 家符合条件",
};

static void AppendUtf8String(std::vector<int>& cps, const std::string& s) {
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = (unsigned char)s[i];
        int cp = 0;
        int extra = 0;
        if (c < 0x80) { cp = c; extra = 0; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }
        else { i++; continue; }
        for (int j = 1; j <= extra; j++) {
            if (i + j >= s.size()) { cp = -1; break; }
            cp = (cp << 6) | ((unsigned char)s[i + j] & 0x3F);
        }
        if (cp >= 0) cps.push_back(cp);
        i += 1 + extra;
    }
}

static void AppendCodepointsFromFile(std::vector<int>& cps, const std::string& path) {
    std::ifstream fin(path, std::ios::binary);
    if (!fin.is_open()) return;
    std::string line;
    while (std::getline(fin, line)) {
        AppendUtf8String(cps, line);
    }
}

static void ScanDirectory(std::vector<int>& cps, const std::string& root,
                          const std::vector<std::string>& extensions) {
    if (!std::filesystem::exists(root)) return;
    try {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(root)) {
            if (!entry.is_regular_file()) continue;
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            if (std::find(extensions.begin(), extensions.end(), ext) != extensions.end()) {
                AppendCodepointsFromFile(cps, entry.path().string());
            }
        }
    } catch (...) {
        // 忽略文件系统错误（如权限拒绝）
    }
}

static std::vector<int> BuildCodepoints() {
    std::vector<int> cps;

    // ASCII + 常用符号
    static const char* kSymbols =
        " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~"
        "★☆●■□▲▼◆◇→←↑↓"
        "，。、；：？！…—～·‘’“”""''（）《》〈〉【】「」『』"
        "＋－×÷＝≠≈≤≥¥";
    AppendUtf8String(cps, kSymbols);

    // 格式化/构建用字符串
    for (const char* s : kExtraStrings) AppendUtf8String(cps, s);

    // 提取项目源代码和头文件中的所有码位
    ScanDirectory(cps, "include", {".h"});
    ScanDirectory(cps, "src", {".cpp", ".h"});
    AppendCodepointsFromFile(cps, "main.cpp");

    // 提取所有数据文件中的码位
    ScanDirectory(cps, "data", {".txt"});

    // 排序并去重
    std::sort(cps.begin(), cps.end());
    cps.erase(std::unique(cps.begin(), cps.end()), cps.end());
    return cps;
}

bool Load(int sizePx) {
    if (g_loaded) return true;

    LoadScale();
    std::vector<int> cps = BuildCodepoints();

    const char* candidates[] = {
        "resources/fonts/simhei.ttf",
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/simsun.ttc",
    };

    for (const char* path : candidates) {
        if (!FileExists(path)) continue;
        g_font = LoadFontEx(path, sizePx, cps.data(), (int)cps.size());
        if (g_font.texture.id != 0) {
            SetTextureFilter(g_font.texture, TEXTURE_FILTER_BILINEAR);
            g_loaded = true;

            // 同时加载 Material Icons 图标字体（仅加载导航用到的 7 个码位）
            static const int kIconCodepoints[] = {
                0xE55B, // map
                0xE8B6, // search
                0xE87E, // favorite_border
                0xF20C, // leaderboard
                0xE838, // star
                0xE530, // directions
                0xE8B8, // settings
            };
            const char* iconPath = "resources/fonts/MaterialIcons-Regular.ttf";
            if (FileExists(iconPath)) {
                g_iconFont = LoadFontEx(iconPath, 48,
                                        const_cast<int*>(kIconCodepoints),
                                        (int)(sizeof(kIconCodepoints) / sizeof(kIconCodepoints[0])));
                if (g_iconFont.texture.id != 0) {
                    SetTextureFilter(g_iconFont.texture, TEXTURE_FILTER_BILINEAR);
                    g_iconLoaded = true;
                    TraceLog(LOG_INFO, "FONT: 已加载图标字体 %s", iconPath);
                }
            }
            if (!g_iconLoaded) {
                TraceLog(LOG_WARNING, "FONT: 未能加载图标字体，将回退到几何图形");
            }

            TraceLog(LOG_INFO, "FONT: 已加载 %s (%d 个码位, %dpx)",
                     path, (int)cps.size(), sizePx);
            return true;
        }
    }

    TraceLog(LOG_WARNING, "FONT: 未能加载中文字体，使用默认字体");
    g_font = GetFontDefault();
    return false;
}

const Font& Get() {
    if (!g_loaded) {
        static Font defaultFont = GetFontDefault();
        return defaultFont;
    }
    return g_font;
}

void Unload() {
    if (g_loaded && g_font.texture.id != 0) {
        UnloadFont(g_font);
        g_font = { 0 };
        g_loaded = false;
    }
    if (g_iconLoaded && g_iconFont.texture.id != 0) {
        UnloadFont(g_iconFont);
        g_iconFont = { 0 };
        g_iconLoaded = false;
    }
}

const Font& GetIconFont() {
    if (!g_iconLoaded) {
        static Font defaultFont = GetFontDefault();
        return defaultFont;
    }
    return g_iconFont;
}

float GetScale() {
    return g_fontScale;
}

void SetScale(float scale) {
    g_fontScale = std::max(0.7f, std::min(1.5f, scale));
    SaveScale();
}

int Size(int baseSize) {
    return std::max(7, (int)(baseSize * g_fontScale * kFontBaseMul));
}

} // namespace fontmgr
