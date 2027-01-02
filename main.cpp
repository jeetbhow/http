#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include "http.h"
#include "server.h"

const std::string HOST = "localhost";
constexpr std::uint16_t PORT = 8080;

int main() {
    std::string_view raw_request =
        "GET /search?q=http+parser&page=2 HTTP/1.1\r\n"
        "Host: example.com:8080\r\n"
        "User-Agent: Mozilla/5.0 (X11; Linux x86_64)\r\n"
        "Accept: text/html, application/json;q=0.9\r\n"
        "Cookie: session=abc123; theme=dark\r\n"
        "Connection: keep-alive\r\n"
        "\r\n";

    http::Result<http::Request> result = http::Request::parse(raw_request);
    
    if (!result) {
        std::cerr << "Failed to parse request: " << result.error() << "\n";
        return 1;
    }

    const auto& request = *result;
    std::cout << "Parsed request successfully.\n";
    std::cout << "Method: " << static_cast<int>(request.method) << "\n";
    std::cout << "Target: " << request.target << "\n";
    std::cout << "Version: " << static_cast<int>(request.version) << "\n";
    
    for (const auto& header : request.headers) {
        std::cout << "Header: " << header.name << " = " << header.value << "\n";
    }

    server::Server server;
    server::Result<void> listening = server.listen(HOST, PORT);

    if (!listening) {
        std::cerr << listening.error() << "\n";
        return 1;
    }

    // `listen` returns straight away, so keep the program (and its socket) open until Enter is pressed
    std::cout << "Listening on " << HOST << " port " << PORT << ". Press Enter to stop.\n";
    std::cin.get();

    return 0;
}
