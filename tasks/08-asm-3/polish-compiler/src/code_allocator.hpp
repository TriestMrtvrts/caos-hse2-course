#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

class CodeAllocator {
  public:
    CodeAllocator();
    ~CodeAllocator();
    CodeAllocator(const CodeAllocator&) = delete;
    CodeAllocator& operator=(const CodeAllocator&) = delete;
    CodeAllocator(CodeAllocator&&) = delete;
    CodeAllocator& operator=(CodeAllocator&&) = delete;

    void* Allocate(const std::vector<uint8_t>& code);

  private:
    struct Block {
        void* ptr;
        size_t size;
    };

    std::vector<Block> blocks_;
    uint8_t* current_ptr_ = nullptr;
    size_t current_remaining_ = 0;
};