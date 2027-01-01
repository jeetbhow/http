#include "http.h"

#include <algorithm>
#include <ranges>
#include <string_view>
#include <vector>


std::expected<http::Method, std::string> http::parse_method(std::string_view method) {
    if (method == "GET") return http::Method::GET;
    if (method == "POST") return http::Method::POST;
    if (method == "PUT") return http::Method::PUT;
    if (method == "DELETE") return http::Method::DELETE;
    return std::unexpected("Invalid HTTP method");
}

std::expected<http::Version, std::string> http::parse_version(std::string_view version) {
    if (version == "HTTP/1.0") return http::Version::HTTP1;
    if (version == "HTTP/1.1") return http::Version::HTTP1_1;
    return std::unexpected("Invalid HTTP version");
}

std::expected<http::RequestLine, std::string> http::Parser::parse_request_line(std::string_view request_line) {
    // Strip the line terminator, if present
    if (request_line.ends_with("\r\n")) {
        request_line.remove_suffix(2);
    }

    // Split the request line into method, target, and version
    auto split = request_line | 
        std::views::split(' ') |
        std::views::transform([](auto part) { return std::string_view(part.begin(), part.end()); });
        
        auto parts = std::ranges::to<std::vector>(split);
        if (parts.size() != 3 || std::ranges::any_of(parts, std::ranges::empty)) {
            return std::unexpected("Invalid request line");
        }

        auto method = http::parse_method(parts[0]);
        if (!method) {
            return std::unexpected(method.error());
        }

        auto version = http::parse_version(parts[2]);
        if (!version) {
            return std::unexpected(version.error());
        }

        return RequestLine{*method, std::string(parts[1]), *version};
}

std::expected<std::vector<http::Header>, std::string> http::Parser::parse_headers(std::string_view headers) {
    std::vector<Header> result;

    while (true) {
        const auto end = headers.find("\r\n");
        if (end == std::string_view::npos) {
            return std::unexpected("Unterminated header section");
        }

        const auto line = headers.substr(0, end);
        headers.remove_prefix(end + 2);
        if (line.empty()) {
            return result;  // blank line: end of headers
        }

        const auto colon = line.find(':');
        const auto name = line.substr(0, colon);
        if (colon == std::string_view::npos || name.empty() || name.contains(' ') || name.contains('\t')
            || line.find_first_of({"\r\n\0", 3}) != std::string_view::npos) {
            return std::unexpected("Invalid header line");
        }

        // Trim spaces and tabs around the value
        auto value = line.substr(colon + 1);
        value.remove_prefix(std::min(value.find_first_not_of(" \t"), value.size()));
        value.remove_suffix(value.size() - (value.find_last_not_of(" \t") + 1));

        result.emplace_back(std::string(name), std::string(value));
    }
}
