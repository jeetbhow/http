#include "http.h"

#include <algorithm>
#include <ranges>
#include <string_view>
#include <vector>

namespace http {

Result<Method> parse_method(std::string_view method) {
    if (method == "GET") return Method::GET;
    if (method == "POST") return Method::POST;
    if (method == "PUT") return Method::PUT;
    if (method == "DELETE") return Method::DELETE;
    return std::unexpected("Invalid HTTP method");
}

Result<Version> parse_version(std::string_view version) {
    if (version == "HTTP/1.0") return Version::HTTP1;
    if (version == "HTTP/1.1") return Version::HTTP1_1;
    return std::unexpected("Invalid HTTP version");
}

Result<Request> Parser::parse([[maybe_unused]] std::string_view request) {
    const auto end_of_request_line = request.find("\r\n");
    if (end_of_request_line == std::string_view::npos) {
        return std::unexpected("Invalid request: missing request line");
    }

    const std::string_view request_line = request.substr(0, end_of_request_line);
    request.remove_prefix(end_of_request_line + 2);

    Result<RequestLine> request_line_result = parse_request_line(request_line);
    if (!request_line_result) {
        return std::unexpected(request_line_result.error());
    }

    Result<std::vector<Header>> headers_result = parse_headers(request);
    if (!headers_result) {
        return std::unexpected(headers_result.error());
    }

    const auto& [method, path, version] = *request_line_result;
    return Request{method, path, version, *headers_result};
}

Result<RequestLine> Parser::parse_request_line(std::string_view request_line) {
    // Strip the line terminator, if present
    if (request_line.ends_with("\r\n")) {
        request_line.remove_suffix(2);
    }

    // Split the request line into method, target, and version
    const std::vector<std::string_view> parts = std::ranges::to<std::vector>(
        request_line |
        std::views::split(' ') |
        std::views::transform([](auto part) { return std::string_view(part.begin(), part.end()); }));

        if (parts.size() != 3 || std::ranges::any_of(parts, std::ranges::empty)) {
            return std::unexpected("Invalid request line");
        }

        Result<Method> method = parse_method(parts[0]);
        if (!method) {
            return std::unexpected(method.error());
        }

        Result<Version> version = parse_version(parts[2]);
        if (!version) {
            return std::unexpected(version.error());
        }

        return RequestLine{*method, std::string(parts[1]), *version};
}

Result<std::vector<Header>> Parser::parse_headers(std::string_view headers) {
    std::vector<Header> result;

    while (true) {
        const auto end = headers.find("\r\n");
        if (end == std::string_view::npos) {
            return std::unexpected("Unterminated header section");
        }

        const std::string_view line = headers.substr(0, end);
        headers.remove_prefix(end + 2);
        if (line.empty()) {
            return result;  // blank line: end of headers
        }

        const auto colon = line.find(':');
        const std::string_view name = line.substr(0, colon);
        if (colon == std::string_view::npos || name.empty() || name.contains(' ') || name.contains('\t')
            || line.find_first_of({"\r\n\0", 3}) != std::string_view::npos) {
            return std::unexpected("Invalid header line");
        }

        // Trim spaces and tabs around the value
        std::string_view value = line.substr(colon + 1);
        value.remove_prefix(std::min(value.find_first_not_of(" \t"), value.size()));
        value.remove_suffix(value.size() - (value.find_last_not_of(" \t") + 1));

        result.emplace_back(std::string(name), std::string(value));
    }
}

}  // namespace http
