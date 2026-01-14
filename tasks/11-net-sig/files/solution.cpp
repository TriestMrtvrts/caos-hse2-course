#include <array>
#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <vector>

static volatile sig_atomic_t g_term = 0;
static volatile sig_atomic_t g_req = -1;

static void handler(int sig) {
    if (sig == SIGTERM) {
        g_term = 1;
        return;
    }
    if (sig >= SIGRTMIN && sig <= SIGRTMIN + 20) {
        g_req = sig - SIGRTMIN;
    }
}

int main(int argc, char* argv[]) {
    int n = argc - 1;
    if (n < 0 || n > 20) {
        return 0;
    }

    std::vector<long long> sums((size_t)n, 0);
    std::vector<int> fds((size_t)n, -2);
    std::vector<size_t> have((size_t)n, 0);
    std::vector<std::array<char, 16>> buf((size_t)n);

    std::printf("%d\n", (int)::getpid());
    std::fflush(stdout);

    struct sigaction sa{};

    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (::sigaction(SIGTERM, &sa, nullptr) != 0) {
        return 0;
    }
    for (int i = 0; i < n; ++i) {
        (void)::sigaction(SIGRTMIN + i, &sa, nullptr);
    }

    sigset_t blockset;
    sigemptyset(&blockset);
    sigaddset(&blockset, SIGTERM);
    for (int i = 0; i < n; ++i) {
        sigaddset(&blockset, SIGRTMIN + i);
    }

    int cur = -1;

    for (;;) {
        if (g_term) {
            for (int i = 0; i < n; ++i) {
                std::printf("%lld\n", sums[(size_t)i]);
            }
            std::fflush(stdout);
            return 0;
        }

        if (g_req != -1) {
            int idx = g_req;
            g_req = -1;
            if (0 <= idx && idx < n && fds[(size_t)idx] != -1) {
                cur = idx;
            } else {
                cur = -1;
            }
        }

        if (cur == -1) {
            sigset_t prev;
            (void)::sigprocmask(SIG_BLOCK, &blockset, &prev);
            while (!g_term && g_req == -1) {
                (void)::sigsuspend(&prev);
            }
            (void)::sigprocmask(SIG_SETMASK, &prev, nullptr);
            continue;
        }

        if (fds[(size_t)cur] == -2) {
            int fd = ::open(argv[cur + 1], O_RDONLY);
            if (fd >= 0) {
                fds[(size_t)cur] = fd;
            } else {
                if (errno != EINTR) {
                    fds[(size_t)cur] = -1;
                    cur = -1;
                }
            }
            continue;
        }

        size_t need = 16 - have[(size_t)cur];
        ssize_t r = ::read(fds[(size_t)cur],
                           buf[(size_t)cur].data() + have[(size_t)cur], need);

        if (r == 0) {
            ::close(fds[(size_t)cur]);
            fds[(size_t)cur] = -1;
            have[(size_t)cur] = 0;
            cur = -1;
            continue;
        }

        if (r < 0) {
            if (errno == EINTR) {
                continue;
            }
            ::close(fds[(size_t)cur]);
            fds[(size_t)cur] = -1;
            have[(size_t)cur] = 0;
            cur = -1;
            continue;
        }

        have[(size_t)cur] += (size_t)r;
        if (have[(size_t)cur] < 16) {
            continue;
        }

        char tmp[16];
        std::memcpy(tmp, buf[(size_t)cur].data(), 15);
        tmp[15] = '\0';
        long long v = std::strtoll(tmp, nullptr, 10);
        sums[(size_t)cur] += v;
        have[(size_t)cur] = 0;
    }
}