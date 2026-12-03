#pragma once

// Complexity:
// - submit: O(1) amortized (blocks if bounded queue is full)
// - Space: O(queue_capacity + num_threads)

#include <cstddef>
#include <functional>
#include <future>
#include <memory>
#include <thread>
#include <type_traits>
#include <vector>

#include "dsa/queue.hpp"

namespace compressx::performance {

class ThreadPool {
public:
    explicit ThreadPool(std::size_t num_threads = 0, std::size_t queue_capacity = 0)
        : num_threads_(num_threads == 0 ? default_thread_count() : num_threads),
          queue_(queue_capacity == 0 ? num_threads_ * 4 : queue_capacity) {
        workers_.reserve(num_threads_);
        for (std::size_t i = 0; i < num_threads_; ++i) {
            workers_.emplace_back([this] { worker_loop(); });
        }
    }

    ~ThreadPool() { shutdown(); }

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    template <typename Fn>
    auto submit(Fn&& fn) -> std::future<std::invoke_result_t<Fn>> {
        using R = std::invoke_result_t<Fn>;
        auto task = std::make_shared<std::packaged_task<R()>>(std::forward<Fn>(fn));
        std::future<R> fut = task->get_future();
        queue_.push([task]() { (*task)(); });
        return fut;
    }

    std::size_t thread_count() const noexcept { return num_threads_; }

    void shutdown() {
        queue_.close();
        for (auto& t : workers_) {
            if (t.joinable()) {
                t.join();
            }
        }
        workers_.clear();
    }

    static std::size_t default_thread_count() noexcept {
        const unsigned hc = std::thread::hardware_concurrency();
        return hc == 0 ? 4u : static_cast<std::size_t>(hc);
    }

private:
    std::size_t num_threads_;
    compressx::dsa::BoundedQueue<std::function<void()>> queue_;
    std::vector<std::thread> workers_;

    void worker_loop() {
        std::function<void()> task;
        while (queue_.pop(task)) {
            if (task) {
                task();
            }
        }
    }
};

} // namespace compressx::performance
