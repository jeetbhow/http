#pragma once

#include <string>
#include <string_view>
#include <expected>
#include <tuple>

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

    static std::expected<Method, std::string> parse_method(std::string_view method);
    static std::expected<Version, std::string> parse_version(std::string_view version);

    struct Request {
        Method method;
        std::string path;
        Version version;
    };

    using Path = std::string;
    using RequestLine = std::tuple<Method, Path, Version>;

    class Parser {
    public:
        Parser() = default;

    private:
        friend class ParserTest;

        std::expected<RequestLine, std::string> parse_request_line(std::string_view request_line);

        std::string_view request_;
        std::size_t idx_ = 0;
    };
}