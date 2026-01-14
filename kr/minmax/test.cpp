#include <algorithm>
#include <vector>

#include <cstddef>
#include <cstdint>

#include <pcg-random.hpp>

#include <catch2/catch_get_random_seed.hpp>
#include <catch2/catch_test_macros.hpp>

struct RetPack {
    int64_t a;
    uint64_t b;
};

extern "C" RetPack Call(int64_t number, void* a, void* b, size_t size);

template <typename T>
void Check(std::vector<T> a, T candidate, bool flag) {
    INFO("Candidate = " << candidate);
    for (size_t i = 0; i < a.size(); ++i) {
        INFO("Element #" << i << " = " << a[i]);
    }
    if (flag) {
        REQUIRE(*std::max_element(a.begin(), a.end()) == candidate);
    } else {
        REQUIRE(*std::min_element(a.begin(), a.end()) == candidate);
    }
}

TEST_CASE("SimpleFalse") {
    std::vector<int64_t> a = {-1, -2, 0};
    Check(a, Call(false, a.data(), a.data() + a.size(), 0).a, false);
}

TEST_CASE("SimpleTrue") {
    std::vector<uint64_t> a = {5, 10, 2, 18, 4, 8};
    Check(a, Call(true, a.data(), nullptr, a.size()).b, true);
}

TEST_CASE("CornerCases") {
    {
        std::vector<int64_t> a = {INT64_MAX, INT64_MIN, 0};
        Check(a, Call(false, a.data(), a.data() + a.size(), 0).a, false);
    }
    {
        std::vector<uint64_t> a = {UINT64_MAX, UINT64_MAX / 2, 0};
        Check(a, Call(true, a.data(), nullptr, a.size()).b, true);
    }
}

TEST_CASE("Stress test") {
    PCGRandom rng{Catch::getSeed()};
    rng.Warmup();

    for (size_t i = 0; i < 30; ++i) {
        bool flag = rng.Generate32() % 2;
        size_t size = rng.Generate32() % 100'000 + 1;
        if (!flag) {
            std::vector<int64_t> arr(size, 0);
            for (size_t i = 0; i < size; i++) {
                arr[i] = static_cast<int64_t>(rng.Generate64() >> 1) *
                         (1 - 2 * static_cast<int64_t>(rng.Generate32() % 2));
            }
            Check(arr, Call(flag, arr.data(), arr.data() + arr.size(), 0).a,
                  flag);
        } else {
            std::vector<uint64_t> arr(size, 0);
            for (size_t i = 0; i < size; i++) {
                arr[i] = rng.Generate64();
            }
            Check(arr, Call(flag, arr.data(), nullptr, arr.size()).b, flag);
        }
    }
}
