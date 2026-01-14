#include "collatz.h"

#include <catch2/catch_get_random_seed.hpp>
#include <catch2/catch_test_macros.hpp>

#include <pcg-random.hpp>

TEST_CASE("Simple") {
    PCGRandom rng{Catch::getSeed()};

    for (size_t i = 0; i < 100'000; ++i) {
        auto r = rng.Generate64();
        if (r == 0) {
            continue;
        }
        INFO("value = " << r);
        REQUIRE(Converges(r));
    }

    REQUIRE(!Converges(0));
}
