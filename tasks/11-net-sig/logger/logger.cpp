#include <arpa/inet.h>
#include <netdb.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <iostream>

namespace {

volatile sig_atomic_t stop_flag = 0;

void SigTermHandler(int) {
    stop_flag = 1;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        return 0;
    }

    struct sigaction sa{};
    sa.sa_handler = SigTermHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGTERM, &sa, nullptr);

    int port = std::atoi(argv[1]);

    int sock = socket(AF_INET6, SOCK_DGRAM, 0);
    if (sock < 0) {
        return 0;
    }

    int off = 0;
    setsockopt(sock, IPPROTO_IPV6, IPV6_V6ONLY, &off, sizeof(off));

    sockaddr_in6 addr{};
    addr.sin6_family = AF_INET6;
    addr.sin6_addr = in6addr_any;
    addr.sin6_port = htons(port);

    if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        close(sock);
        return 0;
    }

    char buffer[1024 + 1];

    while (!stop_flag) {
        sockaddr_in6 src{};
        socklen_t src_len = sizeof(src);

        ssize_t n = recvfrom(sock, buffer, 1024, 0,
                             reinterpret_cast<sockaddr*>(&src), &src_len);

        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }

        buffer[n] = '\0';

        char addr_str[INET6_ADDRSTRLEN];
        inet_ntop(AF_INET6, &src.sin6_addr, addr_str, sizeof(addr_str));
        uint16_t src_port = ntohs(src.sin6_port);

        std::cout << '[' << addr_str << ':' << src_port << "] " << buffer
                  << '\n';
        std::cout.flush();
    }

    close(sock);
    return 0;
}