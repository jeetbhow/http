#pragma once

#include <cstdint>
#include <expected>
#include <string>

#include "router.h"

namespace server {
    template <typename T>
    using Result = std::expected<T, std::string>;

    class Server {
    public:
        explicit Server(router::Router router);
        ~Server();

        // The server owns its socket, so it can't be copied
        Server(const Server&) = delete;
        Server& operator=(const Server&) = delete;

        // Accepts connections on a host name or IP address (e.g. "localhost", "127.0.0.1" or "::1") and port.
        // Blocks forever, returning only if something fails.
        Result<void> listen(const std::string& host, std::uint16_t port);

    private:
        // Opens the server socket, ready to accept connections
        Result<void> bind(const std::string& host, std::uint16_t port);

        router::Router router_;
        int socket_ = -1;  // -1 means not listening
    };

}  // namespace server
