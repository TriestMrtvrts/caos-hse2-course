#include "implication.hpp"

#include <thread>
#include <vector>

struct SegmentResult {
    bool if_true;
    bool if_false;
};

static bool ApplyResult(bool input, const SegmentResult& seg) {
    return input ? seg.if_true : seg.if_false;
}

bool Implication(const std::vector<bool>& input) {
    if (input.empty()) {
        return true;
    }

    constexpr int kNumThreads = 4;
    size_t n = input.size();

    if (n < 10000) {
        bool res = true;
        for (size_t i = 0; i < n; ++i) {
            res = (!res || input[i]);
        }
        return res;
    }

    size_t chunk_size = n / kNumThreads;
    std::vector<SegmentResult> results(kNumThreads);
    std::thread threads[4];

    for (int t = 0; t < kNumThreads; ++t) {
        size_t start = t * chunk_size;
        size_t end = (t == kNumThreads - 1) ? n : (t + 1) * chunk_size;

        threads[t] = std::thread([&input, &results, t, start, end]() {
            bool res_true = true;
            bool res_false = false;

            for (size_t i = start; i < end; ++i) {
                bool val = input[i];
                res_true = (!res_true || val);
                res_false = (!res_false || val);
            }

            results[t] = {res_true, res_false};
        });
    }

    for (int t = 0; t < kNumThreads; ++t) {
        threads[t].join();
    }

    bool result = true;
    for (int t = 0; t < kNumThreads; ++t) {
        result = ApplyResult(result, results[t]);
    }

    return result;
}