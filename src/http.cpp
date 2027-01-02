#include "http.h"

#include <algorithm>
#include <cctype>
#include <format>
#include <ranges>
#include <string_view>
#include <vector>

namespace http {

namespace {

std::string_view reason_phrase(int status) {
    switch (status) {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 301: return "Moved Permanently";
        case 302: return "Found";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 500: return "Internal Server Error";
        default: return "";  // the reason phrase is allowed to be empty
    }
}

// Header names are case-insensitive
bool is_content_length(std::string_view name) {
    return std::ranges::equal(name, std::string_view("content-length"), {},
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

}  // namespace

Result<Method> Method::parse(std::string_view method) {
    if (method == "GET") return GET;
    if (method == "POST") return POST;
    if (method == "PUT") return PUT;
    if (method == "DELETE") return DELETE;
    return std::unexpected("Invalid HTTP method");
}

std::string_view Method::to_string() const {
    switch (value_) {
        case GET: return "GET";
        case POST: return "POST";
        case PUT: return "PUT";
        case DELETE: return "DELETE";
    }
    return "UNKNOWN";
}

Result<Version> Version::parse(std::string_view version) {
    if (version == "HTTP/1.0") return HTTP1;
    if (version == "HTTP/1.1") return HTTP1_1;
    return std::unexpected("Invalid HTTP version");
}

std::string_view Version::to_string() const {
    switch (value_) {
        case HTTP1: return "HTTP/1.0";
        case HTTP1_1: return "HTTP/1.1";
    }
    return "UNKNOWN";
}

std::string Response::to_string() const {
    std::string result = std::format("HTTP/1.1 {} {}\r\n", status, reason_phrase(status));

    for (const auto& [name, value] : headers) {
        if (!is_content_length(name)) {
            result += std::format("{}: {}\r\n", name, value);
        }
    }

    // 1xx and 204 responses never have a body
    if (status < 200 || status == 204) {
        return result + "\r\n";
    }

    result += std::format("Content-Length: {}\r\n\r\n", body.size());
    result += body;
    return result;
}

Result<Request> Request::parse(std::string_view request) {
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

    const auto& [method, target, version] = *request_line_result;
    return Request{method, target, version, *headers_result};
}

Result<RequestLine> parse_request_line(std::string_view request_line) {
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

    Result<Method> method = Method::parse(parts[0]);
    if (!method) {
        return std::unexpected(method.error());
    }

    Result<Version> version = Version::parse(parts[2]);
    if (!version) {
        return std::unexpected(version.error());
    }

    return RequestLine{*method, std::string(parts[1]), *version};
}

Result<std::vector<Header>> parse_headers(std::string_view headers) {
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
        if (colon == std::string_view::npos 
            || name.empty() 
            || name.contains(' ') 
            || name.contains('\t')
            || line.find_first_of({"\r\n\0", 3}) != std::string_view::npos
        ) {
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
