#pragma once

#include <string>
#include <string_view>
#include <expected>
#include <tuple>
#include <vector>

namespace http {
    template <typename T>
    using Result = std::expected<T, std::string>;

    class Method {
    public:
        enum Value {
            GET,
            POST,
            PUT,
            DELETE
        };

        Method() = default;
        Method(Value value) : value_(value) {}

        static Result<Method> parse(std::string_view method);
        std::string_view to_string() const;

        // Router needs this for comparisons
        auto operator<=>(const Method&) const = default;

    private:
        Value value_ = GET;
    };

    class Version {
    public:
        enum Value {
            HTTP1,
            HTTP1_1
        };

        Version() = default;
        Version(Value value) : value_(value) {}

        static Result<Version> parse(std::string_view version);
        std::string_view to_string() const;

        auto operator<=>(const Version&) const = default;

    private:
        Value value_ = HTTP1;
    };

    struct Header {
        std::string name;
        std::string value;
    };

    using RequestLine = std::tuple<Method, std::string, Version>;

    Result<RequestLine> parse_request_line(std::string_view request_line);
    Result<std::vector<Header>> parse_headers(std::string_view headers);

    struct Request {
        Method method;
        std::string target;
        Version version;
        std::vector<Header> headers;

        static Result<Request> parse(std::string_view request);
    };

    struct Response {
        int status = 200;
        std::vector<Header> headers;
        std::string body;

        // The bytes to send back to the client. `Content-Length` is always computed from `body`.
        std::string serialize() const;
    };
}