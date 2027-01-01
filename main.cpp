#include <iostream>
#include <string_view>
#include "http.h"

int main(int argc, char **argv) {
    std::string_view raw_request =
        "GET /search?q=http+parser&page=2 HTTP/1.1\r\n"
        "Host: example.com:8080\r\n"
        "User-Agent: Mozilla/5.0 (X11; Linux x86_64)\r\n"
        "Accept: text/html, application/json;q=0.9\r\n"
        "Cookie: session=abc123; theme=dark\r\n"
        "Connection: keep-alive\r\n"
        "\r\n";
        
    http::Parser parser;
    http::Result<http::Request> result = parser.parse(raw_request);
    
    if (!result) {
        std::cerr << "Failed to parse request: " << result.error() << "\n";
        return 1;
    }

    const auto& request = *result;
    std::cout << "Parsed request successfully.\n";
    std::cout << "Method: " << static_cast<int>(request.method) << "\n";
    std::cout << "Path: " << request.path << "\n";
    std::cout << "Version: " << static_cast<int>(request.version) << "\n";
    
    for (const auto& header : request.headers) {
        std::cout << "Header: " << header.name << " = " << header.value << "\n";
    }

    return 0;
}
