// FoodExplorer - 双向链表（自定义实现）
// 用于收藏夹服务
//
// 每个节点维护两个指针：
//   prev → 前驱节点（头节点为 nullptr）
//   next → 后继节点（尾节点为 nullptr）
//
// 核心操作复杂度：
//   追加（PushBack）  O(1) - 直接挂在 tail 后面
//   删除（Remove）    O(N) - 遍历链表查找满足条件的节点
//   遍历（ForEach）   O(N) - 从头到尾或从尾到头
//   清空（Clear）     O(N) - 逐个释放节点内存
//
// 与 std::list 的区别：
//   - 不使用内存分配器，直接用 new/delete
//   - 暴露 Node 指针，允许外部直接操作链结构
//   - 禁止拷贝，允许移动

#pragma once
#include <cstddef>
#include <functional>
#include <stdexcept>

namespace ds {

template <typename T>
class DoublyLinkedList {
public:
    struct Node {
        T value;
        Node* prev = nullptr;
        Node* next = nullptr;
        explicit Node(const T& v) : value(v) {}
        explicit Node(T&& v) : value(std::move(v)) {}
    };

    DoublyLinkedList() = default;
    ~DoublyLinkedList() { Clear(); }

    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    DoublyLinkedList(DoublyLinkedList&& other) noexcept {
        head_ = other.head_; tail_ = other.tail_; size_ = other.size_;
        other.head_ = other.tail_ = nullptr; other.size_ = 0;
    }

    void PushBack(const T& value) {
        Node* node = new Node(value);
        AppendNode(node);
    }
    void PushBack(T&& value) {
        Node* node = new Node(std::move(value));
        AppendNode(node);
    }

    bool Remove(const std::function<bool(const T&)>& predicate) {
        Node* cur = head_;
        while (cur) {
            if (predicate(cur->value)) {
                RemoveNode(cur);
                return true;
            }
            cur = cur->next;
        }
        return false;
    }

    void Clear() {
        Node* cur = head_;
        while (cur) {
            Node* next = cur->next;
            delete cur;
            cur = next;
        }
        head_ = tail_ = nullptr;
        size_ = 0;
    }

    bool Empty() const { return size_ == 0; }
    std::size_t Size() const { return size_; }

    Node* Head() const { return head_; }
    Node* Tail() const { return tail_; }

    template <typename Func>
    void ForEach(Func&& func) const {
        Node* cur = head_;
        while (cur) {
            func(cur->value);
            cur = cur->next;
        }
    }

    template <typename Func>
    void ForEachReverse(Func&& func) const {
        Node* cur = tail_;
        while (cur) {
            func(cur->value);
            cur = cur->prev;
        }
    }

private:
    void AppendNode(Node* node) {
        if (!tail_) {
            head_ = tail_ = node;
        } else {
            tail_->next = node;
            node->prev = tail_;
            tail_ = node;
        }
        ++size_;
    }

    void RemoveNode(Node* node) {
        if (node->prev) node->prev->next = node->next;
        else head_ = node->next;
        if (node->next) node->next->prev = node->prev;
        else tail_ = node->prev;
        delete node;
        --size_;
    }

    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace ds
