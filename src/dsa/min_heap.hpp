#pragma once

// Complexity:
// - push / pop: O(log n) worst-case, O(1) amortized for push
// - top / size / empty: O(1)
// - Space: O(n)

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace compressx::dsa {

template <typename T, typename Compare = std::less<T>>
class MinHeap {
public:
    MinHeap() = default;
    explicit MinHeap(Compare comp) : comp_(std::move(comp)) {}

    void push(const T& value) {
        data_.push_back(value);
        sift_up(data_.size() - 1);
    }

    void push(T&& value) {
        data_.push_back(std::move(value));
        sift_up(data_.size() - 1);
    }

    template <typename... Args>
    void emplace(Args&&... args) {
        data_.emplace_back(std::forward<Args>(args)...);
        sift_up(data_.size() - 1);
    }

    void pop() {
        if (data_.empty()) {
            throw std::out_of_range("MinHeap::pop on empty heap");
        }
        data_[0] = std::move(data_.back());
        data_.pop_back();
        if (!data_.empty()) {
            sift_down(0);
        }
    }

    const T& top() const {
        if (data_.empty()) {
            throw std::out_of_range("MinHeap::top on empty heap");
        }
        return data_[0];
    }

    T extract_min() {
        if (data_.empty()) {
            throw std::out_of_range("MinHeap::extract_min on empty heap");
        }
        T min_val = std::move(data_[0]);
        data_[0] = std::move(data_.back());
        data_.pop_back();
        if (!data_.empty()) {
            sift_down(0);
        }
        return min_val;
    }

    bool empty() const noexcept { return data_.empty(); }
    std::size_t size() const noexcept { return data_.size(); }
    void reserve(std::size_t n) { data_.reserve(n); }
    void clear() noexcept { data_.clear(); }

private:
    std::vector<T> data_;
    Compare comp_{};

    void sift_up(std::size_t idx) {
        while (idx > 0) {
            std::size_t parent = (idx - 1) / 2;
            if (comp_(data_[idx], data_[parent])) {
                std::swap(data_[idx], data_[parent]);
                idx = parent;
            } else {
                break;
            }
        }
    }

    void sift_down(std::size_t idx) {
        const std::size_t n = data_.size();
        while (true) {
            std::size_t left = 2 * idx + 1;
            std::size_t right = 2 * idx + 2;
            std::size_t smallest = idx;

            if (left < n && comp_(data_[left], data_[smallest])) {
                smallest = left;
            }
            if (right < n && comp_(data_[right], data_[smallest])) {
                smallest = right;
            }
            if (smallest == idx) {
                break;
            }
            std::swap(data_[idx], data_[smallest]);
            idx = smallest;
        }
    }
};

} // namespace compressx::dsa
