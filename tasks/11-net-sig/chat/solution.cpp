#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static int term_pipe_fd[2] = {-1, -1};
static volatile sig_atomic_t need_exit = 0;

static void OnSigTerm(int) {
    need_exit = 1;
    if (term_pipe_fd[1] != -1) {
        char one = 1;
        ssize_t rc = write(term_pipe_fd[1], &one, 1);
        (void)rc;
    }
}

static bool MakeNonBlocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        return false;
    }
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
}

static void SafeClose(int& fd) {
    if (fd >= 0) {
        close(fd);
        fd = -1;
    }
}

static int OpenTcpListener(uint16_t port) {
    int listen_fd = socket(AF_INET6, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        return -1;
    }

    int yes = 1;
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) <
            0 ||
        setsockopt(listen_fd, SOL_SOCKET, SO_REUSEPORT, &yes, sizeof(yes)) <
            0) {
        SafeClose(listen_fd);
        return -1;
    }

    sockaddr_in6 addr{};
    addr.sin6_family = AF_INET6;
    addr.sin6_addr = in6addr_any;
    addr.sin6_port = htons(port);

    if (bind(listen_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) !=
            0 ||
        listen(listen_fd, 16) != 0 || !MakeNonBlocking(listen_fd)) {
        SafeClose(listen_fd);
        return -1;
    }

    return listen_fd;
}

static bool UnixAlreadyUsed(const char* path) {
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        return false;
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", path);

    bool used =
        (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0);
    close(fd);
    return used;
}

static int OpenUnixListener(const char* path) {
    struct stat st;
    if (lstat(path, &st) == 0) {
        if (UnixAlreadyUsed(path)) {
            errno = EADDRINUSE;
            return -1;
        }
        unlink(path);
    }

    int listen_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        return -1;
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", path);

    if (bind(listen_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) !=
            0 ||
        listen(listen_fd, 16) != 0 || !MakeNonBlocking(listen_fd)) {
        SafeClose(listen_fd);
        return -1;
    }

    return listen_fd;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        return 1;
    }

    char* tail = nullptr;
    long port_val = std::strtol(argv[1], &tail, 10);
    if (!tail || *tail != '\0' || port_val <= 0 || port_val > 65535) {
        return 1;
    }

    uint16_t listen_port = static_cast<uint16_t>(port_val);
    const char* unix_socket_path = argv[2];

    if (pipe(term_pipe_fd) != 0) {
        return 1;
    }

    MakeNonBlocking(term_pipe_fd[0]);
    MakeNonBlocking(term_pipe_fd[1]);

    std::signal(SIGPIPE, SIG_IGN);

    struct sigaction sa{};
    sa.sa_handler = OnSigTerm;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGTERM, &sa, nullptr);

    int tcp_listener = OpenTcpListener(listen_port);
    if (tcp_listener < 0) {
        return 1;
    }

    int unix_listener = OpenUnixListener(unix_socket_path);
    if (unix_listener < 0) {
        SafeClose(tcp_listener);
        return 1;
    }

    std::vector<int> peers;

    auto accept_clients = [&](int server_fd) {
        while (true) {
            int client_fd = accept(server_fd, nullptr, nullptr);
            if (client_fd < 0) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    break;
                }
                break;
            }
            MakeNonBlocking(client_fd);
            peers.push_back(client_fd);
        }
    };

    while (!need_exit) {
        std::vector<pollfd> poll_list;
        poll_list.reserve(3 + peers.size());

        poll_list.push_back({term_pipe_fd[0], POLLIN, 0});
        poll_list.push_back({tcp_listener, POLLIN, 0});
        poll_list.push_back({unix_listener, POLLIN, 0});

        for (int fd : peers) {
            short ev = POLLIN;
#ifdef POLLRDHUP
            ev |= POLLRDHUP;
#endif
            poll_list.push_back({fd, ev, 0});
        }

        int ready = poll(poll_list.data(), poll_list.size(), -1);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }

        if (poll_list[0].revents & POLLIN) {
            char drain[64];
            while (read(term_pipe_fd[0], drain, sizeof(drain)) > 0) {
            }
            break;
        }

        size_t peer_count = peers.size();
        for (size_t i = 0; i < peer_count; ++i) {
            int src_fd = peers[i];
            if (src_fd < 0) {
                continue;
            }

            short re = poll_list[3 + i].revents;

            if (re & POLLIN) {
                char buf[4096];
                ssize_t got = recv(src_fd, buf, sizeof(buf), 0);

                if (got > 0) {
                    for (size_t j = 0; j < peer_count; ++j) {
                        if (i == j) {
                            continue;
                        }
                        int dst_fd = peers[j];
                        if (dst_fd < 0) {
                            continue;
                        }

                        if (send(dst_fd, buf, got, MSG_NOSIGNAL) < 0) {
                            if (errno == EPIPE || errno == ECONNRESET ||
                                errno == ENOTCONN) {
                                SafeClose(peers[j]);
                            }
                        }
                    }
                } else {
                    SafeClose(peers[i]);
                }
            } else if (re & (POLLHUP | POLLERR
#ifdef POLLRDHUP
                             | POLLRDHUP
#endif
                             )) {
                SafeClose(peers[i]);
            }
        }

        peers.erase(std::remove(peers.begin(), peers.end(), -1), peers.end());

        if (poll_list[1].revents & POLLIN) {
            accept_clients(tcp_listener);
        }
        if (poll_list[2].revents & POLLIN) {
            accept_clients(unix_listener);
        }
    }

    for (int fd : peers) {
        SafeClose(fd);
    }

    SafeClose(tcp_listener);
    SafeClose(unix_listener);
    SafeClose(term_pipe_fd[0]);
    SafeClose(term_pipe_fd[1]);

    unlink(unix_socket_path);
    return 0;
}