#include "syscalls.hpp"
#include <sys/syscall.h>

int Pipe2(int* pipes, int flags) {
    long ret;
    asm volatile("syscall"
                 : "=a"(ret)
                 : "a"(SYS_pipe2), "D"(pipes), "S"(flags)
                 : "rcx", "r11", "memory");
    return static_cast<int>(ret);
}

int Open(const char* filename, int flags, mode_t mode) {
    long ret;
    asm volatile("syscall"
                 : "=a"(ret)
                 : "a"(SYS_open), "D"(filename), "S"(flags),
                   "d"(static_cast<long>(mode))
                 : "rcx", "r11", "memory");
    return static_cast<int>(ret);
}

int Close(int fd) {
    long ret;
    asm volatile("syscall"
                 : "=a"(ret)
                 : "a"(SYS_close), "D"(static_cast<long>(fd))
                 : "rcx", "r11");
    return static_cast<int>(ret);
}

ssize_t Write(int fd, const char* buf, size_t count) {
    long ret;
    asm volatile("syscall"
                 : "=a"(ret)
                 : "a"(SYS_write), "D"(static_cast<long>(fd)), "S"(buf),
                   "d"(static_cast<long>(count))
                 : "rcx", "r11", "memory");
    return static_cast<ssize_t>(ret);
}

ssize_t Read(int fd, char* buf, size_t count) {
    long ret;
    asm volatile("syscall"
                 : "=a"(ret)
                 : "a"(SYS_read), "D"(static_cast<long>(fd)), "S"(buf),
                   "d"(static_cast<long>(count))
                 : "rcx", "r11", "memory");
    return static_cast<ssize_t>(ret);
}

void* MMap(void* mem, size_t len, int prot, int flags, int fd, off_t offset) {
    long ret;
    register long r10 asm("r10") = static_cast<long>(flags);
    register long r8 asm("r8") = static_cast<long>(fd);
    register long r9 asm("r9") = static_cast<long>(offset);
    asm volatile("syscall"
                 : "=a"(ret)
                 : "a"(SYS_mmap), "D"(mem), "S"(static_cast<long>(len)),
                   "d"(static_cast<long>(prot)), "r"(r10), "r"(r8), "r"(r9)
                 : "rcx", "r11", "memory");
    return reinterpret_cast<void*>(ret);
}

int MUnMap(void* addr, size_t len) {
    long ret;
    asm volatile("syscall"
                 : "=a"(ret)
                 : "a"(SYS_munmap), "D"(addr), "S"(static_cast<long>(len))
                 : "rcx", "r11", "memory");
    return static_cast<int>(ret);
}