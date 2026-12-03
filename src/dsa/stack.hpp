#pragma once

// Complexity:
// - push: O(1) amortized
// - pop / top / size / empty: O(1)
// - Space: O(n)

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace compressx::dsa {

template <typename T>
class Stack {
public:
    Stack() = default;

    void push(const T& value) { data_.push_back(value); }
    void push(T&& value) { data_.push_back(std::move(value)); }

    template <typename... Args>
    void emplace(Args&&... args) {
        data_.emplace_back(std::forward<Args>(args)...);
    }

    void pop() {
        if (data_.empty()) {
            throw std::out_of_range("Stack::pop on empty stack");
        }
        data_.pop_back();
    }

    T& top() {
        if (data_.empty()) {
            throw std::out_of_range("Stack::top on empty stack");
        }
        return data_.back();
    }

    const T& top() const {
        if (data_.empty()) {
            throw std::out_of_range("Stack::top on empty stack");
        }
        return data_.back();
    }

    bool empty() const noexcept { return data_.empty(); }
    std::size_t size() const noexcept { return data_.size(); }
    void clear() noexcept { data_.clear(); }
    void reserve(std::size_t n) { data_.reserve(n); }

private:
    std::vector<T> data_;
};

} // namespace compressx::dsa
