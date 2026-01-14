#pragma once

#include <atomic>
#include <climits>
#include <linux/futex.h>
#include <sys/syscall.h>
#include <unistd.h>

class RWLock {
  public:
    RWLock() : state_(0), waiting_writers_(0) {
    }

    RWLock(const RWLock&) = delete;
    RWLock& operator=(const RWLock&) = delete;

    RWLock(RWLock&&) = delete;
    RWLock& operator=(RWLock&&) = delete;

    void ReadLock() {
        while (true) {
            while (waiting_writers_.load(std::memory_order_acquire) > 0) {
                FutexWait(waiting_writers_, waiting_writers_.load());
            }

            uint32_t current = state_.load(std::memory_order_acquire);

            if ((current & kWriterMask) ||
                waiting_writers_.load(std::memory_order_acquire) > 0) {
                FutexWait(state_, current);
                continue;
            }

            if (state_.compare_exchange_weak(current, current + 1,
                                             std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
                return;
            }
        }
    }

    void WriteLock() {
        waiting_writers_.fetch_add(1, std::memory_order_release);

        while (true) {
            uint32_t expected = 0;
            if (state_.compare_exchange_weak(expected, kWriterMask,
                                             std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
                waiting_writers_.fetch_sub(1, std::memory_order_release);
                return;
            }
            FutexWait(state_, expected);
        }
    }

    bool ReadTryLock() {
        while (true) {
            if (waiting_writers_.load(std::memory_order_acquire) > 0) {
                return false;
            }

            uint32_t current = state_.load(std::memory_order_acquire);
            if (current & kWriterMask) {
                return false;
            }

            if (state_.compare_exchange_weak(current, current + 1,
                                             std::memory_order_acquire,
                                             std::memory_order_relaxed)) {
                return true;
            }
        }
    }

    bool WriteTryLock() {
        uint32_t expected = 0;
        return state_.compare_exchange_strong(expected, kWriterMask,
                                              std::memory_order_acquire,
                                              std::memory_order_relaxed);
    }

    void WriteUnlock() {
        state_.store(0, std::memory_order_release);
        FutexWakeAll(state_);
        FutexWakeAll(waiting_writers_);
    }

    void ReadUnlock() {
        uint32_t prev = state_.fetch_sub(1, std::memory_order_release);
        if ((prev & kReaderMask) == 1) {
            FutexWakeAll(state_);
        }
    }

  private:
    static constexpr uint32_t kWriterMask = 1u << 31;
    static constexpr uint32_t kReaderMask = ~kWriterMask;

    std::atomic<uint32_t> state_;
    std::atomic<uint32_t> waiting_writers_;

    void FutexWait(std::atomic<uint32_t>& futex, uint32_t expected) {
        syscall(SYS_futex, reinterpret_cast<uint32_t*>(&futex),
                FUTEX_WAIT_PRIVATE, expected, nullptr, nullptr, 0);
    }

    void FutexWakeAll(std::atomic<uint32_t>& futex) {
        syscall(SYS_futex, reinterpret_cast<uint32_t*>(&futex),
                FUTEX_WAKE_PRIVATE, INT_MAX, nullptr, nullptr, 0);
    }
};