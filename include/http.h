#pragma once

#include <string>
#include <string_view>
#include <expected>
#include <tuple>
#include <vector>

namespace http {
    template <typename T>
    using Result = std::expected<T, std::string>;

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

    Result<Method> parse_method(std::string_view method);
    Result<Version> parse_version(std::string_view version);

    struct Header {
        std::string name;
        std::string value;
    };

    struct Request {
        Method method;
        std::string target;
        Version version;
        std::vector<Header> headers;
    };

    struct Response {
        int status = 200;
        std::vector<Header> headers;
        std::string body;

        // The bytes to send back to the client. `Content-Length` is always computed from `body`.
        std::string serialize() const;
    };

    using RequestLine = std::tuple<Method, std::string, Version>;

    class Parser {
    public:
        Parser() = default;

        Result<Request> parse(std::string_view request);

    private:
        friend class ParserTest;

        Result<RequestLine> parse_request_line(std::string_view request_line);
        Result<std::vector<Header>> parse_headers(std::string_view headers);
    };
}