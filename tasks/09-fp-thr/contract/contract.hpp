#pragma once

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <tuple>
#include <utility>

template <class T>
struct SharedState {
    std::mutex mtx;
    std::condition_variable cv;
    std::optional<T> value;
    std::atomic<size_t> ref_count{2};

    void Release() {
        if (ref_count.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            delete this;
        }
    }
};

template <class T>
struct Future;

template <class T>
struct Promise {
    template <class U>
    friend std::pair<Future<U>, Promise<U>> CreateContract();

    Promise(const Promise&) = delete;
    Promise& operator=(const Promise&) = delete;

    Promise(Promise&& other) noexcept : state_(other.state_) {
        other.state_ = nullptr;
    }

    Promise& operator=(Promise&& other) noexcept {
        if (this != &other) {
            if (state_) {
                state_->Release();
            }
            state_ = other.state_;
            other.state_ = nullptr;
        }
        return *this;
    }

    ~Promise() {
        if (state_) {
            state_->Release();
        }
    }

    void Set(T value) && {
        {
            std::lock_guard lock(state_->mtx);
            state_->value = std::move(value);
        }
        state_->cv.notify_one();
    }

  private:
    explicit Promise(SharedState<T>* state) : state_(state) {
    }

    SharedState<T>* state_;
};

template <class T>
struct Future {
    template <class U>
    friend std::pair<Future<U>, Promise<U>> CreateContract();

    Future(const Future&) = delete;
    Future& operator=(const Future&) = delete;

    Future(Future&& other) noexcept : state_(other.state_) {
        other.state_ = nullptr;
    }

    Future& operator=(Future&& other) noexcept {
        if (this != &other) {
            if (state_) {
                state_->Release();
            }
            state_ = other.state_;
            other.state_ = nullptr;
        }
        return *this;
    }

    ~Future() {
        if (state_) {
            state_->Release();
        }
    }

    T Get() && {
        std::unique_lock lock(state_->mtx);
        state_->cv.wait(lock, [this] {
            return state_->value.has_value();
        });
        return std::move(*state_->value);
    }

  private:
    explicit Future(SharedState<T>* state) : state_(state) {
    }

    SharedState<T>* state_;
};

template <class T>
std::pair<Future<T>, Promise<T>> CreateContract() {
    auto* state = new SharedState<T>();
    return {Future<T>(state), Promise<T>(state)};
}