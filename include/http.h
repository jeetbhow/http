#pragma once

#include <string>
#include <string_view>
#include <expected>
#include <tuple>
#include <vector>

namespace http {
    enum class Method {
        GET,
        POST,
        PUT,
        DELETE
    };

    enum class Version {
        HTTP1,
        HTTP1_1
    };

    std::expected<Method, std::string> parse_method(std::string_view method);
    std::expected<Version, std::string> parse_version(std::string_view version);

    struct Header {
        std::string name;
        std::string value;
    };

    struct Request {
        Method method;
        std::string path;
        Version version;
        std::vector<Header> headers;
    };

    using Path = std::string;
    using RequestLine = std::tuple<Method, Path, Version>;

    class Parser {
    public:
        Parser() = default;

    private:
        friend class ParserTest;

        std::expected<RequestLine, std::string> parse_request_line(std::string_view request_line);
        std::expected<std::vector<Header>, std::string> parse_headers(std::string_view headers);

        std::string_view request_;
        std::size_t idx_ = 0;
    };
}