// FoodExplorer - 操作历史栈
// 记录导航/筛选/选择状态，支持撤销操作

#pragma once
#include "ds/stack.h"
#include "ui/chrome.h"
#include <string>

namespace services {

struct HistoryState {
    NavPage page = NavPage::Home;
    int selectedId = -1;
    std::string filterKey; // 例如当前筛选视图标签
};

class HistoryService {
public:
    void Push(const HistoryState& state);
    bool CanUndo() const { return stack_.Size() > 1; }
    HistoryState Undo();
    HistoryState Current() const { return stack_.Empty() ? HistoryState{} : stack_.Top(); }
    void Clear() { stack_.Clear(); }
    std::size_t Size() const { return stack_.Size(); }

    void Load();
    void Save() const;

private:
    ds::Stack<HistoryState> stack_;
};

HistoryService& GetHistory();

} // namespace services
