#include "server.h"

#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <memory>

namespace server {
    Server::~Server() {
        if (socket_ != -1) {
            close(socket_);
        }
    }

    Result<void> Server::listen(const std::string& host, std::uint16_t port) {
        const Result<void> bound = bind(host, port);
        if (!bound) {
            return bound;
        }

        while (true) {
            const int client = accept(socket_, nullptr, nullptr);
            if (client == -1) {
                // Interrupted, or the client left before we got to it: neither is a problem with the server
                if (errno == EINTR || errno == ECONNABORTED) {
                    continue;
                }
                return std::unexpected(std::string("Failed to accept connection: ") + std::strerror(errno));
            }

            // TODO: read the request and send a response
            close(client);
        }
    }

    Result<void> Server::bind(const std::string& host, std::uint16_t port) {
        if (socket_ != -1) {
            return std::unexpected("Already listening");
        }

        addrinfo hints{};
        hints.ai_family = AF_UNSPEC;  // IPv4 or IPv6
        hints.ai_socktype = SOCK_STREAM;

        addrinfo* found = nullptr;
        const int status = getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &found);
        if (status != 0) {
            return std::unexpected("Failed to resolve " + host + ": " + gai_strerror(status));
        }
        
        const std::unique_ptr<addrinfo, decltype(&freeaddrinfo)> addresses(found, freeaddrinfo);

        // A name can resolve to several addresses, so use the first one that works
        std::string reason;
        for (const addrinfo* address = addresses.get(); address; address = address->ai_next) {
            const int fd = socket(address->ai_family, address->ai_socktype, address->ai_protocol);
            if (fd == -1) {
                reason = std::strerror(errno);
                continue;
            }

            // Allow restarting on the same port right away, while old connections are still winding down
            const int reuse = 1;

            // `::bind` and `::listen` are the system calls, not the methods of this class
            if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) == 0
                && ::bind(fd, address->ai_addr, address->ai_addrlen) == 0
                && ::listen(fd, SOMAXCONN) == 0
            ) {
                socket_ = fd;
                return {};
            }

            reason = std::strerror(errno);
            close(fd);
        }

        return std::unexpected("Failed to listen on " + host + " port " + std::to_string(port) + ": " + reason);
    }

}  // namespace server
