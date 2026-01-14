#include "code_allocator.hpp"

#include <algorithm>
#include <cstring>
#include <sys/mman.h>

CodeAllocator::CodeAllocator() = default;

CodeAllocator::~CodeAllocator() {
    for (auto& block : blocks_) {
        if (block.ptr) {
            munmap(block.ptr, block.size);
        }
    }
}

void* CodeAllocator::Allocate(const std::vector<uint8_t>& code) {
    if (code.empty()) {
        return nullptr;
    }

    const size_t size = code.size();
    if (size > current_remaining_) {
        const size_t block_size = std::max(size, static_cast<size_t>(65536));
        void* ptr =
            mmap(nullptr, block_size, PROT_READ | PROT_WRITE | PROT_EXEC,
                 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

        if (ptr == MAP_FAILED) {
            return nullptr;
        }

        blocks_.push_back({ptr, block_size});
        current_ptr_ = static_cast<uint8_t*>(ptr);
        current_remaining_ = block_size;
    }

    void* result = current_ptr_;
    std::memcpy(result, code.data(), size);

    current_ptr_ += size;
    current_remaining_ -= size;

    return result;
}
