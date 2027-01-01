#include <gtest/gtest.h>

#include <optional>
#include <string>

#include "http.h"

TEST(Basic, AddsNumbers) {
    EXPECT_EQ(1 + 1, 2);
}

// Must be in namespace http to match `friend class ParserTest`.
namespace http {
    class ParserTest : public ::testing::Test {
    protected:
        std::expected<RequestLine, std::string> parse_request_line(std::string_view request) {
            Parser parser;
            parser.request_ = request;
            return parser.parse_request_line(request);
        }
    };

    TEST_F(ParserTest, RejectsEmptyRequest) {
        EXPECT_FALSE(parse_request_line("").has_value());
    }

    TEST_F(ParserTest, ParsesRequestLine) {
        const auto result = parse_request_line("POST /example HTTP/1.1\r\n");

        ASSERT_TRUE(result.has_value()) << result.error();
        const auto& [method, target, version] = *result;
        EXPECT_EQ(method, Method::POST);
        EXPECT_EQ(target, "/example");
        EXPECT_EQ(version, Version::HTTP1_1);
    }

    TEST_F(ParserTest, ParsesRequestLineWithoutTerminator) {
        const auto result = parse_request_line("GET / HTTP/1.1");

        EXPECT_TRUE(result.has_value()) << result.error();
    }

    struct RequestLineCase {
        std::string name;
        std::string input;
    };

    class RejectedRequestLineTest : public ParserTest,
                                    public ::testing::WithParamInterface<RequestLineCase> {};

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

    struct MethodCase {
        std::string name;
        std::string input;
        std::optional<Method> expected;  // nullopt means rejected
    };

    class ParseMethodTest : public ::testing::TestWithParam<MethodCase> {};

    TEST_P(ParseMethodTest, ReturnsExpectedResult) {
        const auto result = parse_method(GetParam().input);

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
        const auto result = parse_version(GetParam().input);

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
}
