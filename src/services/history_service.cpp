// FoodExplorer - 操作历史栈实现

#include "services/history_service.h"
#include <fstream>
#include <string>
#include <vector>

namespace services {

static std::string Trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static int PageToInt(NavPage p) {
    return static_cast<int>(p);
}

static NavPage IntToPage(int v) {
    if (v < 0 || v >= static_cast<int>(NavPage::Count)) return NavPage::Home;
    return static_cast<NavPage>(v);
}

void HistoryService::Push(const HistoryState& state) {
    if (!stack_.Empty()) {
        const auto& top = stack_.Top();
        if (top.page == state.page && top.selectedId == state.selectedId && top.filterKey == state.filterKey)
            return; // 去重：连续相同状态只保留一次
    }
    stack_.Push(state);
}

HistoryState HistoryService::Undo() {
    if (stack_.Size() <= 1) return stack_.Empty() ? HistoryState{} : stack_.Top();
    stack_.Pop();
    return stack_.Top();
}

void HistoryService::Load() {
    stack_.Clear();
    std::ifstream fin("data/history.txt");
    if (!fin.is_open()) {
        stack_.Push(HistoryState{}); // 默认首页
        return;
    }
    std::string line;
    while (std::getline(fin, line)) {
        line = Trim(line);
        if (line.empty() || line[0] == '#') continue;
        HistoryState st;
        st.page = IntToPage(std::atoi(line.substr(0, line.find('|')).c_str()));
        size_t p1 = line.find('|');
        if (p1 != std::string::npos) {
            size_t p2 = line.find('|', p1 + 1);
            st.selectedId = std::atoi(line.substr(p1 + 1, p2 - p1 - 1).c_str());
            if (p2 != std::string::npos) st.filterKey = line.substr(p2 + 1);
        }
        stack_.Push(st);
    }
    if (stack_.Empty()) stack_.Push(HistoryState{});
}

void HistoryService::Save() const {
    std::ofstream fout("data/history.txt");
    if (!fout.is_open()) return;
    fout << "# FoodExplorer - 操作历史栈（页面|选中id|筛选键）\n";
    // 从栈底到栈顶导出
    auto states = stack_.ToVector();
    for (auto it = states.begin(); it != states.end(); ++it) {
        fout << PageToInt(it->page) << "|" << it->selectedId << "|" << it->filterKey << "\n";
    }
}

HistoryService& GetHistory() {
    static HistoryService instance;
    return instance;
}

} // namespace services
