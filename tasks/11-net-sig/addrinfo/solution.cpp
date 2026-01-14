#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>

#include <cstring>
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::string host, service;
    while (std::cin >> host >> service) {
        addrinfo hints{};
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;

        addrinfo* res = nullptr;
        int ret = getaddrinfo(host.c_str(), service.c_str(), &hints, &res);
        if (ret != 0) {
            std::cout << gai_strerror(ret) << "\n";
            continue;
        }

        bool first = true;
        uint32_t best_ip = 0;
        uint16_t best_port = 0;
        in_addr best_addr{};

        for (addrinfo* p = res; p != nullptr; p = p->ai_next) {
            auto* addr = reinterpret_cast<sockaddr_in*>(p->ai_addr);

            uint32_t ip_host_order = ntohl(addr->sin_addr.s_addr);
            uint16_t port = ntohs(addr->sin_port);

            if (first || ip_host_order < best_ip) {
                first = false;
                best_ip = ip_host_order;
                best_port = port;
                best_addr = addr->sin_addr;
            }
        }

        freeaddrinfo(res);

        if (first) {
            std::cout << "No address associated with hostname\n";
        } else {
            std::cout << inet_ntoa(best_addr) << ":" << best_port << "\n";
        }
    }

    return 0;
}