#include <condition_variable>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

struct Task {
    uint32_t id;
    uint32_t a;
    uint32_t n;
    uint32_t m;
};

uint32_t Compute(uint32_t a, uint32_t n, uint32_t m) {
    if (m == 1) {
        return 0;
    }
    uint64_t res = a % m;
    for (uint32_t i = 0; i < n; ++i) {
        res = (res * res) % m;
    }
    return static_cast<uint32_t>(res);
}

int main() {
    std::queue<Task> q;
    std::mutex q_mutex;
    std::condition_variable cv;
    bool done = false;

    std::mutex out_mutex;

    auto worker = [&]() {
        while (true) {
            Task task;
            {
                std::unique_lock lock(q_mutex);
                cv.wait(lock, [&] {
                    return done || !q.empty();
                });

                if (q.empty()) {
                    if (done) {
                        return;
                    }
                    continue;
                }

                task = q.front();
                q.pop();
            }

            uint32_t ans = Compute(task.a, task.n, task.m);

            {
                std::lock_guard lock(out_mutex);
                std::cout << "<" << task.id << "> " << ans << "\n";
            }
        }
    };

    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i) {
        threads.emplace_back(worker);
    }

    uint32_t a, n, m;
    uint32_t id = 1;
    while (std::cin >> a >> n >> m) {
        {
            std::lock_guard lock(q_mutex);
            q.push(Task{id, a, n, m});
        }
        cv.notify_one();
        ++id;
    }

    {
        std::lock_guard lock(q_mutex);
        done = true;
    }
    cv.notify_all();

    for (auto& t : threads) {
        t.join();
    }

    return 0;
}