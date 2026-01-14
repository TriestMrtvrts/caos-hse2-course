#include <overload.hpp>
#include <polish-compiler.hpp>

#include "code_allocator.hpp"

#include <cstring>
#include <vector>

struct PolishCompiler::Impl {
    CodeAllocator code_allocator_;
    std::vector<uint8_t> code_;
    size_t stack_size_ = 0;
    bool has_error_ = false;

    void emit(uint8_t b) {
        code_.push_back(b);
    }

    void emit(std::initializer_list<uint8_t> bytes) {
        code_.insert(code_.end(), bytes.begin(), bytes.end());
    }

    void emit(const std::vector<uint8_t>& bytes) {
        code_.insert(code_.end(), bytes.begin(), bytes.end());
    }

    void emit32(uint32_t val) {
        uint8_t bytes[4];
        std::memcpy(bytes, &val, 4);
        code_.insert(code_.end(), bytes, bytes + 4);
    }

    void emit64(uint64_t val) {
        uint8_t bytes[8];
        std::memcpy(bytes, &val, 8);
        code_.insert(code_.end(), bytes, bytes + 8);
    }

    bool CheckStack(size_t required) {
        if (stack_size_ < required) {
            has_error_ = true;
            return false;
        }
        return true;
    }

    void* Compile(std::span<const PolishOp> program, size_t nargs) {
        code_.clear();
        code_.reserve(program.size() * 16);

        stack_size_ = nargs;
        has_error_ = false;
        if (nargs > 6) {
            return nullptr;
        }
        const std::vector<std::vector<uint8_t>> arg_regs = {
            {0x57}, {0x56}, {0x52}, {0x51}, {0x41, 0x50}, {0x41, 0x51}};
        for (size_t i = 0; i < nargs; ++i) {
            emit(arg_regs[i]);
        }
        for (const auto& op : program) {
            if (has_error_) {
                break;
            }

            std::visit(Overload{
                           [this](BinaryOp op) {
                               if (!CheckStack(2)) {
                                   return;
                               }
                               switch (op.kind) {
                               case BinaryOp::Add:
                                   emit({0x58});
                                   emit({0x48, 0x01, 0x04, 0x24});
                                   break;
                               case BinaryOp::Sub:
                                   emit({0x58});
                                   emit({0x48, 0x29, 0x04, 0x24});
                                   break;
                               case BinaryOp::Mult:
                                   emit({0x5A, 0x58, 0x48, 0xF7, 0xE2, 0x50});
                                   break;
                               }
                               stack_size_ -= 1;
                           },
                           [this](Duplicate op) {
                               if (!CheckStack(op.from + 1)) {
                                   return;
                               }

                               uint64_t offset = op.from * 8;
                               if (offset <= 127) {
                                   emit({0xFF, 0x74, 0x24});
                                   emit(static_cast<uint8_t>(offset));
                               } else {
                                   emit({0xFF, 0xB4, 0x24});
                                   emit32(static_cast<uint32_t>(offset));
                               }
                               stack_size_++;
                           },
                           [this](Push op) {
                               if (op.value <= 127) {
                                   emit({0x6A});
                                   emit(static_cast<uint8_t>(op.value));
                               } else if (op.value <= 0x7FFFFFFF) {
                                   emit({0x68});
                                   emit32(op.value);
                               } else {
                                   emit({0xB8});
                                   emit32(op.value);
                                   emit({0x50});
                               }
                               stack_size_++;
                           },
                           [this](Pop) {
                               if (!CheckStack(1)) {
                                   return;
                               }
                               emit({0x58});
                               stack_size_--;
                           },
                           [this](Swap) {
                               if (!CheckStack(2)) {
                                   return;
                               }
                               emit({0x58, 0x5A, 0x50, 0x52});
                           },
                           [this](TraceElement op) {
                               if (!CheckStack(op.index + 1)) {
                                   return;
                               }
                               bool needs_padding = (stack_size_ % 2 != 0);
                               emit({0x50});
                               emit({0x57});
                               emit({0x56});
                               if (needs_padding) {
                                   emit({0x52});
                               }
                               emit({0x48, 0xBF});
                               emit64(reinterpret_cast<uint64_t>(op.data));

                               uint64_t offset = 8 * op.index + 24;
                               if (needs_padding) {
                                   offset += 8;
                               }

                               if (offset <= 127) {
                                   emit({0x48, 0x8B, 0x74, 0x24});
                                   emit(static_cast<uint8_t>(offset));
                               } else {
                                   emit({0x48, 0x8B, 0xB4, 0x24});
                                   emit32(static_cast<uint32_t>(offset));
                               }

                               emit({0x48, 0xB8});
                               emit64(reinterpret_cast<uint64_t>(op.trace_fn));

                               emit({0xFF, 0xD0});

                               if (needs_padding) {
                                   emit({0x5A});
                               }

                               emit({0x5E});
                               emit({0x5F});
                               emit({0x58});
                           },
                       },
                       op);
        }
        if (has_error_ || stack_size_ != 1) {
            return nullptr;
        }
        emit({0x58});
        emit({0xC3});
        return code_allocator_.Allocate(code_);
    }
};

PolishCompiler::PolishCompiler() : impl_(std::make_unique<Impl>()) {
}

PolishCompiler::~PolishCompiler() = default;

void* PolishCompiler::Compile(std::span<const PolishOp> program, size_t args) {
    return impl_->Compile(program, args);
}
