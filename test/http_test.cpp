#include <gtest/gtest.h>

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
}
