#pragma once

#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

struct Limbo {
    void Wait(int h) {
        {
            std::lock_guard lk(mutex_);
            if (height_ >= h) {
                return;
            }
        }

        auto waiter = std::make_shared<Waiter>();

        {
            std::lock_guard lk(mutex_);
            if (height_ >= h) {
                return;
            }
            waiters_[h].push_back(waiter);
        }

        std::unique_lock lk(waiter->mtx);
        waiter->cv.wait(lk, [&] {
            return waiter->ready;
        });
    }

    void Raise(int h) {
        std::map<int, std::vector<std::shared_ptr<Waiter>>> to_wake;

        {
            std::lock_guard lk(mutex_);
            height_ = h;

            auto it = waiters_.begin();
            while (it != waiters_.end() && it->first <= height_) {
                to_wake.emplace(it->first, std::move(it->second));
                it = waiters_.erase(it);
            }
        }

        for (auto& [_, vec] : to_wake) {
            for (auto& w : vec) {
                {
                    std::lock_guard lk(w->mtx);
                    w->ready = true;
                }
                w->cv.notify_one();
            }
        }
    }

  private:
    struct Waiter {
        std::mutex mtx;
        std::condition_variable cv;
        bool ready = false;
    };

    int height_ = 0;
    std::mutex mutex_;
    std::map<int, std::vector<std::shared_ptr<Waiter>>> waiters_;
};