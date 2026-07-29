// FoodExplorer - 动态数组栈（自定义实现）
// 用于操作历史 / 撤销服务

#pragma once
#include <cstddef>
#include <utility>
#include <stdexcept>
#include <vector>

namespace ds {

template <typename T>
class Stack {
public:
    Stack() = default;
    ~Stack() { delete[] data_; }

    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;
    Stack(Stack&& other) noexcept {
        data_ = other.data_; size_ = other.size_; cap_ = other.cap_;
        other.data_ = nullptr; other.size_ = 0; other.cap_ = 0;
    }

    void Push(const T& value) {
        EnsureCapacity();
        data_[size_++] = value;
    }
    void Push(T&& value) {
        EnsureCapacity();
        data_[size_++] = std::move(value);
    }

    void Pop() {
        if (size_ == 0) return;
        --size_;
    }

    T& Top() {
        if (size_ == 0) throw std::runtime_error("栈为空");
        return data_[size_ - 1];
    }
    const T& Top() const {
        if (size_ == 0) throw std::runtime_error("栈为空");
        return data_[size_ - 1];
    }

    bool Empty() const { return size_ == 0; }
    std::size_t Size() const { return size_; }

    void Clear() { size_ = 0; }

    // 从栈底到栈顶的顺序导出
    std::vector<T> ToVector() const {
        std::vector<T> v;
        v.reserve(size_);
        for (std::size_t i = 0; i < size_; ++i) v.push_back(data_[i]);
        return v;
    }

private:
    void EnsureCapacity() {
        if (size_ < cap_) return;
        std::size_t newCap = cap_ == 0 ? 8 : cap_ * 2;
        T* newData = new T[newCap];
        for (std::size_t i = 0; i < size_; ++i) newData[i] = std::move(data_[i]);
        delete[] data_;
        data_ = newData;
        cap_ = newCap;
    }

    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t cap_ = 0;
};

} // namespace ds
