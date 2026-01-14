#include <signal.h>
#include <unistd.h>

namespace {

constexpr const char kMessage[] = "We communicate on my terms.\n";

void SignalHandler(int) {
    ssize_t res = write(STDOUT_FILENO, kMessage, sizeof(kMessage) - 1);
    (void)res;
}

}  // namespace

int main() {
    struct sigaction sa{};
    sa.sa_handler = SignalHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;

    sigaction(SIGTERM, &sa, nullptr);

    char buffer[4096];
    while (true) {
        ssize_t n = read(STDIN_FILENO, buffer, sizeof(buffer));
        if (n == 0) {
            break;
        }
        if (n < 0) {
            continue;
        }

        ssize_t written = 0;
        while (written < n) {
            ssize_t w = write(STDOUT_FILENO, buffer + written, n - written);
            if (w > 0) {
                written += w;
            }
        }
    }

    return 0;
}