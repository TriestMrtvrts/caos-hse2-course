#include "utf-trim.hpp"

#include <catch2/catch_get_random_seed.hpp>
#include <catch2/catch_test_macros.hpp>

#include <benchmark/compiler.hpp>
#include <benchmark/timer.hpp>

#include <build.hpp>
#include <pcg-random.hpp>

#include <cstddef>
#include <utility>

using namespace std::literals;

TEST_CASE("ASCII") {
    PCGRandom rng{Catch::getSeed()};

    for (size_t len : {10, 100, 1000}) {
        for (size_t i = 0; i < 10; ++i) {
            std::string text;
            for (size_t i = 0; i < len; ++i) {
                text.push_back(rng() & 0x7f);
            }

            INFO("Text is " << text);

            for (size_t i = 0; i < 1'000; ++i) {
                size_t l = rng() % (text.size() + 1);
                size_t r = rng() % (text.size() + 1);
                if (l > r) {
                    std::swap(l, r);
                }

                auto s = std::string_view{text}.substr(l, r - l);
                auto trimmed = UTFTrim(s);
                INFO("l = " << l << ", r = " << r);

                if (l == r) {
                    REQUIRE(trimmed == "");
                    continue;
                }

                REQUIRE((void*)trimmed.begin() >= (void*)s.begin());
                REQUIRE((void*)trimmed.end() <= (void*)s.end());
                REQUIRE(trimmed.size() == s.size());
            }
        }
    }
}

constexpr std::u8string_view characters[] = {
    u8"\x7F"sv,       u8"\u07FF"sv, u8"\uFFFF"sv, u8"A"sv,
    u8"\\"sv,         u8"\0"sv,     u8"\u0080"sv, u8"\U00010000"sv,
    u8"\U0010FFFF"sv, u8"\uD7FF"sv, u8"\u0800"sv, u8"\uE000"sv,
    u8"ศ"sv,          u8"ไ"sv,      u8"ඞ"sv,      u8"然"sv,
    u8"二"sv,         u8"第"sv,
};

constexpr size_t kCharsCount = sizeof(characters) / sizeof(characters[0]);

std::pair<std::string, std::vector<std::pair<size_t, size_t>>>
GenString(PCGRandom& rng, size_t len) {
    std::string s;
    s.reserve((5 * len) / 2);

    std::vector<size_t> borders;
    borders.reserve(len + 1);
    borders.push_back(0);
    for (size_t i = 0; i < len; ++i) {
        auto cp = characters[rng() % kCharsCount];
        for (auto x : cp) {
            s.push_back(static_cast<char>(x));
        }
        borders.push_back(s.size());
    }

    std::vector<std::pair<size_t, size_t>> next_border(s.size() + 1,
                                                       {0, s.size()});
    for (auto x : borders) {
        next_border[x] = {x, x};
    }

    for (size_t i = 1; i < next_border.size(); ++i) {
        next_border[i].first =
            std::max(next_border[i - 1].first, next_border[i].first);
    }
    for (size_t i = next_border.size() - 1; i > 0; --i) {
        next_border[i - 1].second =
            std::min(next_border[i].second, next_border[i - 1].second);
    }
    return {std::move(s), std::move(next_border)};
}

TEST_CASE("Correctness") {
    PCGRandom rng{Catch::getSeed()};

    for (auto len : {10, 100, 1000}) {
        for (size_t i = 0; i < 40; ++i) {
            auto [s, index] = GenString(rng, len);

            INFO("Input is " << s);
            for (size_t i = 0; i < 1000; ++i) {
                size_t l = rng() % (s.size() + 1);
                size_t r = rng() % (s.size() + 1);
                if (r < l) {
                    std::swap(l, r);
                }

                INFO("l = " << l << ", r = " << r);
                auto input = std::string_view{s}.substr(l, r - l);
                auto output = UTFTrim(input);
                if (index[l].second >= index[r].first) {
                    REQUIRE(output == "");
                    continue;
                }

                REQUIRE(output != "");
                REQUIRE(output.begin() - s.data() ==
                        static_cast<std::ptrdiff_t>(index[l].second));
                REQUIRE(output.end() - s.data() ==
                        static_cast<std::ptrdiff_t>(index[r].first));
            }
        }
    }
}

TEST_CASE("Performance") {
    if constexpr (kBuildType != BuildType::Release) {
        return;
    }

    PCGRandom rng{Catch::getSeed()};
    auto [s, index] = GenString(rng, 1'000'000);

    CPUTimer timer;
    DoNotReorder();

    for (size_t i = 0; i < 100'000; ++i) {
        size_t l = rng() % (s.size() + 1);
        size_t r = rng() % (s.size() + 1);
        if (l > r) {
            std::swap(l, r);
        }

        auto input = std::string_view{s}.substr(l, r - l);
        auto output = UTFTrim(input);
        if (output.size() > 0 &&
            (output.begin() != s.data() + index[l].second ||
             output.end() != s.data() + index[r].first)) {
            REQUIRE(output.begin() - s.data() ==
                    static_cast<std::ptrdiff_t>(index[l].second));
            REQUIRE(output.end() - s.data() ==
                    static_cast<std::ptrdiff_t>(index[r].first));
        }
    }

    DoNotReorder();

    auto times = timer.GetTimes();
    REQUIRE(times.cpu_time < 100ms);
}
