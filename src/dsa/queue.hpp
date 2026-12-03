#pragma once

// Complexity:
// - Queue: push O(1) amortized, pop/front O(1), space O(n)
// - BoundedQueue: push/pop O(1) under mutex lock, space O(capacity)

#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <stdexcept>
#include <utility>
#include <vector>

namespace compressx::dsa {

template <typename T>
class Queue {
public:
    Queue() = default;

    void push(const T& value) {
        ensure_capacity();
        buffer_[tail_] = value;
        tail_ = (tail_ + 1) % buffer_.size();
        ++size_;
    }

    void push(T&& value) {
        ensure_capacity();
        buffer_[tail_] = std::move(value);
        tail_ = (tail_ + 1) % buffer_.size();
        ++size_;
    }

    void pop() {
        if (size_ == 0) {
            throw std::out_of_range("Queue::pop on empty queue");
        }
        head_ = (head_ + 1) % buffer_.size();
        --size_;
    }

    T& front() {
        if (size_ == 0) {
            throw std::out_of_range("Queue::front on empty queue");
        }
        return buffer_[head_];
    }

    const T& front() const {
        if (size_ == 0) {
            throw std::out_of_range("Queue::front on empty queue");
        }
        return buffer_[head_];
    }

    bool empty() const noexcept { return size_ == 0; }
    std::size_t size() const noexcept { return size_; }

    void clear() noexcept {
        head_ = 0;
        tail_ = 0;
        size_ = 0;
    }

private:
    std::vector<T> buffer_;
    std::size_t head_ = 0;
    std::size_t tail_ = 0;
    std::size_t size_ = 0;

    void ensure_capacity() {
        if (size_ < buffer_.size()) {
            return;
        }
        const std::size_t new_cap = buffer_.empty() ? 8 : buffer_.size() * 2;
        std::vector<T> next(new_cap);
        for (std::size_t i = 0; i < size_; ++i) {
            next[i] = std::move(buffer_[(head_ + i) % buffer_.size()]);
        }
        buffer_ = std::move(next);
        head_ = 0;
        tail_ = size_;
    }
};

template <typename T>
class BoundedQueue {
public:
    explicit BoundedQueue(std::size_t capacity)
        : buffer_(capacity), capacity_(capacity) {
        if (capacity == 0) {
            throw std::invalid_argument("BoundedQueue capacity must be > 0");
        }
    }

    bool push(T item) {
        std::unique_lock<std::mutex> lock(mutex_);
        not_full_.wait(lock, [this] { return closed_ || size_ < capacity_; });
        if (closed_) {
            return false;
        }
        buffer_[tail_] = std::move(item);
        tail_ = (tail_ + 1) % capacity_;
        ++size_;
        lock.unlock();
        not_empty_.notify_one();
        return true;
    }

    bool try_push(T item) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (closed_ || size_ == capacity_) {
            return false;
        }
        buffer_[tail_] = std::move(item);
        tail_ = (tail_ + 1) % capacity_;
        ++size_;
        not_empty_.notify_one();
        return true;
    }

    bool pop(T& out) {
        std::unique_lock<std::mutex> lock(mutex_);
        not_empty_.wait(lock, [this] { return closed_ || size_ > 0; });
        if (size_ == 0) {
            return false;
        }
        out = std::move(buffer_[head_]);
        head_ = (head_ + 1) % capacity_;
        --size_;
        lock.unlock();
        not_full_.notify_one();
        return true;
    }

    bool try_pop(T& out) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (size_ == 0) {
            return false;
        }
        out = std::move(buffer_[head_]);
        head_ = (head_ + 1) % capacity_;
        --size_;
        not_full_.notify_one();
        return true;
    }

    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        closed_ = true;
        not_empty_.notify_all();
        not_full_.notify_all();
    }

    bool is_closed() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return closed_;
    }

    std::size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return size_;
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return size_ == 0;
    }

    std::size_t capacity() const noexcept { return capacity_; }

private:
    mutable std::mutex mutex_;
    std::condition_variable not_empty_;
    std::condition_variable not_full_;
    std::vector<T> buffer_;
    std::size_t capacity_;
    std::size_t head_ = 0;
    std::size_t tail_ = 0;
    std::size_t size_ = 0;
    bool closed_ = false;
};

} // namespace compressx::dsa
