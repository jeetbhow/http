#pragma once

#include <cstdint>
#include <expected>
#include <string>

namespace server {
    template <typename T>
    using Result = std::expected<T, std::string>;

    class Server {
    public:
        Server() = default;
        ~Server();

        // The server owns its socket, so it can't be copied
        Server(const Server&) = delete;
        Server& operator=(const Server&) = delete;

        // Opens the server socket on a host name or IP address (e.g. "localhost", "127.0.0.1" or "::1") and port.
        // Doesn't accept connections yet.
        Result<void> listen(const std::string& host, std::uint16_t port);

    private:
        int socket_ = -1;  // -1 means not listening
    };

}  // namespace server
