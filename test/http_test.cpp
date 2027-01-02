#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "http.h"

namespace http {
    TEST(ParseRequestLineTest, RejectsEmptyRequest) {
        EXPECT_FALSE(parse_request_line("").has_value());
    }

    TEST(ParseRequestLineTest, ParsesRequestLine) {
        const auto result = parse_request_line("POST /example HTTP/1.1\r\n");

        ASSERT_TRUE(result.has_value()) << result.error();
        const auto& [method, target, version] = *result;
        EXPECT_EQ(method, Method::POST);
        EXPECT_EQ(target, "/example");
        EXPECT_EQ(version, Version::HTTP1_1);
    }

    TEST(ParseRequestLineTest, ParsesRequestLineWithoutTerminator) {
        const auto result = parse_request_line("GET / HTTP/1.1");

        EXPECT_TRUE(result.has_value()) << result.error();
    }

    struct RequestLineCase {
        std::string name;
        std::string input;
    };

    class RejectedRequestLineTest : public ::testing::TestWithParam<RequestLineCase> {};

    TEST_P(RejectedRequestLineTest, IsRejected) {
        EXPECT_FALSE(parse_request_line(GetParam().input).has_value());
    }

    INSTANTIATE_TEST_SUITE_P(
        RequestLines, RejectedRequestLineTest,
        ::testing::Values(
            RequestLineCase{"TooFewParts", "GET /"},
            RequestLineCase{"TooManyParts", "GET / HTTP/1.1 extra"},
            RequestLineCase{"TrailingSpace", "GET / HTTP/1.1 "},
            RequestLineCase{"LeadingSpace", " GET / HTTP/1.1"},
            RequestLineCase{"DoubleSpace", "GET  / HTTP/1.1"},
            RequestLineCase{"EmptyTarget", "GET  HTTP/1.1"},
            RequestLineCase{"BadMethod", "FOOBAR / HTTP/1.1"},
            RequestLineCase{"BadVersion", "GET / HTTP/9.9"},
            RequestLineCase{"BareLineFeed", "GET / HTTP/1.1\n"}),
        [](const auto& info) { return info.param.name; });

    struct HeadersCase {
        std::string name;
        std::string input;
        std::vector<std::pair<std::string, std::string>> expected;
    };

    class AcceptedHeadersTest : public ::testing::TestWithParam<HeadersCase> {};

    TEST_P(AcceptedHeadersTest, ReturnsHeaders) {
        const auto result = parse_headers(GetParam().input);

        ASSERT_TRUE(result.has_value()) << result.error();
        std::vector<std::pair<std::string, std::string>> actual;
        for (const auto& [name, value] : *result) {
            actual.emplace_back(name, value);
        }
        EXPECT_EQ(actual, GetParam().expected);
    }

    INSTANTIATE_TEST_SUITE_P(
        Headers, AcceptedHeadersTest,
        ::testing::Values(
            HeadersCase{"NoHeaders", "\r\n", {}},
            HeadersCase{"SingleHeader", "Host: example.com\r\n\r\n", {{"Host", "example.com"}}},
            HeadersCase{"MultipleHeaders", "Host: a\r\nAccept: b\r\n\r\n", {{"Host", "a"}, {"Accept", "b"}}},
            HeadersCase{"NoSpaceAfterColon", "Host:a\r\n\r\n", {{"Host", "a"}}},
            HeadersCase{"TrimsSurroundingWhitespace", "Host: \t a \t \r\n\r\n", {{"Host", "a"}}},
            HeadersCase{"KeepsInnerWhitespace", "User-Agent: a b\r\n\r\n", {{"User-Agent", "a b"}}},
            HeadersCase{"ColonInValue", "Host: a:8080\r\n\r\n", {{"Host", "a:8080"}}},
            HeadersCase{"EmptyValue", "X-Empty:\r\n\r\n", {{"X-Empty", ""}}},
            HeadersCase{"DuplicateNames", "A: 1\r\nA: 2\r\n\r\n", {{"A", "1"}, {"A", "2"}}},
            HeadersCase{"StopsAtBlankLine", "A: 1\r\n\r\nB: 2\r\n\r\n", {{"A", "1"}}}),
        [](const auto& info) { return info.param.name; });

    struct RejectedHeadersCase {
        std::string name;
        std::string input;
    };

    class RejectedHeadersTest : public ::testing::TestWithParam<RejectedHeadersCase> {};

    TEST_P(RejectedHeadersTest, IsRejected) {
        EXPECT_FALSE(parse_headers(GetParam().input).has_value());
    }

    INSTANTIATE_TEST_SUITE_P(
        Headers, RejectedHeadersTest,
        ::testing::Values(
            RejectedHeadersCase{"EmptyInput", ""},
            RejectedHeadersCase{"MissingBlankLine", "Host: a\r\n"},
            RejectedHeadersCase{"UnterminatedLine", "Host: a"},
            RejectedHeadersCase{"MissingColon", "Host a\r\n\r\n"},
            RejectedHeadersCase{"EmptyName", ": a\r\n\r\n"},
            RejectedHeadersCase{"SpaceBeforeColon", "Host : a\r\n\r\n"},
            RejectedHeadersCase{"SpaceInName", "Ho st: a\r\n\r\n"},
            RejectedHeadersCase{"LeadingWhitespace", " Host: a\r\n\r\n"},
            RejectedHeadersCase{"FoldedLine", "A: 1\r\n 2\r\n\r\n"},
            RejectedHeadersCase{"BareLineFeed", "Host: a\n\n"},
            RejectedHeadersCase{"BareCarriageReturnInValue", "A: 1\r2\r\n\r\n"}),
        [](const auto& info) { return info.param.name; });

    struct MethodCase {
        std::string name;
        std::string input;
        std::optional<Method> expected;  // nullopt means rejected
    };

    class ParseMethodTest : public ::testing::TestWithParam<MethodCase> {};

    TEST_P(ParseMethodTest, ReturnsExpectedResult) {
        const auto result = Method::parse(GetParam().input);

        if (GetParam().expected) {
            ASSERT_TRUE(result.has_value()) << result.error();
            EXPECT_EQ(*result, *GetParam().expected);
        } else {
            EXPECT_FALSE(result.has_value());
        }
    }

    INSTANTIATE_TEST_SUITE_P(
        Methods, ParseMethodTest,
        ::testing::Values(
            MethodCase{"Get", "GET", Method::GET},
            MethodCase{"Post", "POST", Method::POST},
            MethodCase{"Put", "PUT", Method::PUT},
            MethodCase{"Delete", "DELETE", Method::DELETE},
            MethodCase{"Unsupported", "FOOBAR", std::nullopt},
            MethodCase{"Lowercase", "get", std::nullopt},
            MethodCase{"Empty", "", std::nullopt},
            MethodCase{"TrailingCharacters", "GETX", std::nullopt}),
        [](const auto& info) { return info.param.name; });

    struct VersionCase {
        std::string name;
        std::string input;
        std::optional<Version> expected;  // nullopt means rejected
    };

    class ParseVersionTest : public ::testing::TestWithParam<VersionCase> {};

    TEST_P(ParseVersionTest, ReturnsExpectedResult) {
        const auto result = Version::parse(GetParam().input);

        if (GetParam().expected) {
            ASSERT_TRUE(result.has_value()) << result.error();
            EXPECT_EQ(*result, *GetParam().expected);
        } else {
            EXPECT_FALSE(result.has_value());
        }
    }

    INSTANTIATE_TEST_SUITE_P(
        Versions, ParseVersionTest,
        ::testing::Values(
            VersionCase{"Http10", "HTTP/1.0", Version::HTTP1},
            VersionCase{"Http11", "HTTP/1.1", Version::HTTP1_1},
            VersionCase{"Unsupported", "HTTP/9.9", std::nullopt},
            VersionCase{"Lowercase", "http/1.1", std::nullopt},
            VersionCase{"Empty", "", std::nullopt},
            VersionCase{"TrailingCharacters", "HTTP/1.10", std::nullopt}),
        [](const auto& info) { return info.param.name; });

    TEST(RequestParseTest, ParsesFullRequest) {
        const auto result = Request::parse("POST /users?id=1 HTTP/1.0\r\nHost: a\r\nAccept: b\r\n\r\n");

        ASSERT_TRUE(result.has_value()) << result.error();
        EXPECT_EQ(result->method, Method::POST);
        EXPECT_EQ(result->target, "/users?id=1");
        EXPECT_EQ(result->version, Version::HTTP1);
        ASSERT_EQ(result->headers.size(), 2u);
        EXPECT_EQ(result->headers[0].name, "Host");
        EXPECT_EQ(result->headers[0].value, "a");
        EXPECT_EQ(result->headers[1].name, "Accept");
        EXPECT_EQ(result->headers[1].value, "b");
    }

    TEST(RequestParseTest, RejectsMissingLineEnding) {
        const auto result = Request::parse("GET / HTTP/1.1");

        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), "Invalid request: missing request line");
    }

    TEST(RequestParseTest, PropagatesHeaderError) {
        const auto result = Request::parse("GET / HTTP/1.1\r\nHost a\r\n\r\n");

        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), "Invalid header line");
    }

    struct ResponseCase {
        std::string name;
        Response response;
        std::string expected;
    };

    class ResponseSerializationTest : public ::testing::TestWithParam<ResponseCase> {};

    TEST_P(ResponseSerializationTest, ReturnsExpectedText) {
        EXPECT_EQ(GetParam().response.serialize(), GetParam().expected);
    }

    INSTANTIATE_TEST_SUITE_P(
        Responses, ResponseSerializationTest,
        ::testing::Values(
            ResponseCase{"StatusHeadersAndBody",
                         {200, {{"Content-Type", "text/plain"}}, "hello"},
                         "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 5\r\n\r\nhello"},
            ResponseCase{"EmptyBody",
                         {404, {}, ""},
                         "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n"},
            ResponseCase{"UnknownStatusHasEmptyReason",
                         {299, {}, ""},
                         "HTTP/1.1 299 \r\nContent-Length: 0\r\n\r\n"},
            ResponseCase{"ReplacesCallerContentLength",
                         {200, {{"content-length", "999"}}, "hi"},
                         "HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nhi"},
            ResponseCase{"NoContentHasNoBody",
                         {204, {}, "ignored"},
                         "HTTP/1.1 204 No Content\r\n\r\n"}),
        [](const auto& info) { return info.param.name; });
}
