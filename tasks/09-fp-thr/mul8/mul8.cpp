#include "mul8.hpp"
#include <cstdint>

void SatMul8(float* f) {
    auto* u = reinterpret_cast<std::uint32_t*>(f);
    std::uint32_t val = *u;
    std::uint32_t sign = val & 0x80000000u;
    std::uint32_t exp = (val >> 23) & 0xFFu;
    std::uint32_t mant = val & 0x7FFFFFu;

    if (exp == 255u) {
        return;
    }

    if (exp > 0u) {
        exp += 3u;
        if (exp >= 255u) {
            exp = 254u;
            mant = 0x7FFFFFu;
        }
        *u = sign | (exp << 23) | mant;
    } else {
        if (mant == 0u) {
            return;
        }

        mant <<= 3;
        if (mant & 0xFF800000u) {
            std::uint32_t new_exp = 0u;

            if (mant & 0x02000000u) {
                new_exp = 3u;
                mant >>= 2;
            } else if (mant & 0x01000000u) {
                new_exp = 2u;
                mant >>= 1;
            } else {
                new_exp = 1u;
            }

            mant &= 0x7FFFFFu;
            *u = sign | (new_exp << 23) | mant;
        } else {
            *u = sign | mant;
        }
    }
}