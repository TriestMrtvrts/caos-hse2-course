#pragma once

#include <condition_variable>
#include <mutex>
#include <optional>
#include <queue>

template <class T>
struct Queue {
    void Push(T value) {
        std::unique_lock<std::mutex> lk(m_);

        if (closed_) {
            return;
        }

        q_.push(std::move(value));
        cv_.notify_one();
    }

    std::optional<T> Pop() {
        std::unique_lock<std::mutex> lk(m_);
        cv_.wait(lk, [&] {
            return !q_.empty() || closed_;
        });

        if (!q_.empty()) {
            T value = std::move(q_.front());
            q_.pop();
            return value;
        }

        return std::nullopt;
    }

    void Close() {
        std::unique_lock<std::mutex> lk(m_);
        closed_ = true;
        cv_.notify_all();
    }

  private:
    std::queue<T> q_;
    bool closed_ = false;

    std::mutex m_;
    std::condition_variable cv_;
};