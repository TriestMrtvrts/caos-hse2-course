#include "storage.hpp"

#include <cstdint>

constexpr size_t kBufferSize = 1024 * 1024;

static inline uintptr_t AlignUp(uintptr_t x, size_t alignment) {
    return (x + alignment - 1) & ~(static_cast<uintptr_t>(alignment) - 1);
}

struct ThreadContext {
    alignas(64) unsigned char buffer[kBufferSize];
    size_t offset = 0;
    Stat* stat = nullptr;
};

thread_local ThreadContext ctx;

void* Alloc(size_t size, size_t alignment) {
    uintptr_t base = reinterpret_cast<uintptr_t>(ctx.buffer);
    uintptr_t cur = base + ctx.offset;
    uintptr_t aligned = AlignUp(cur, alignment);
    size_t new_offset = static_cast<size_t>(aligned - base);

    if (new_offset + size > kBufferSize) {
        return nullptr;
    }

    ctx.offset = new_offset + size;
    if (ctx.stat) {
        ctx.stat->Record(size);
    }
    return reinterpret_cast<void*>(aligned);
}

void Dealloc() {
    ctx.offset = 0;
    if (ctx.stat) {
        ctx.stat->allocation_num = 0;
        ctx.stat->bytes_allocated = 0;
    }
}

void OnThreadStart(Stat* stat) {
    ctx.stat = stat;
    ctx.offset = 0;
    if (ctx.stat) {
        ctx.stat->allocation_num = 0;
        ctx.stat->bytes_allocated = 0;
    }
}

void OnThreadStop() {
    ctx.stat = nullptr;
}