#pragma once

#include <cstdint>

struct JumpBuf {
    std::uint64_t rbx;
    std::uint64_t rbp;
    std::uint64_t r12;
    std::uint64_t r13;
    std::uint64_t r14;
    std::uint64_t r15;
    std::uint64_t rsp;
    std::uint64_t rip;
};

extern "C" std::uint64_t SetJump(JumpBuf* env);
extern "C" [[noreturn]] void LongJump(JumpBuf* env, std::uint64_t value);