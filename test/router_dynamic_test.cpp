#include <gtest/gtest.h>

#include "router.h"

namespace router {
    TEST(DynamicRouteTest, Basic) {
        Router router;

        auto added = router.add(http::Method::GET, "/user/:id", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added.has_value());

        auto result = router.get(http::Method::GET, "/user/123");
        EXPECT_TRUE(result.has_value());
    }

    TEST(DynamicRouteTest, CapturesParamValue) {
        Router router;

        auto added = router.add(http::Method::GET, "/user/:id", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added.has_value());

        auto route = router.get(http::Method::GET, "/user/123");

        ASSERT_TRUE(route.has_value());
        EXPECT_EQ(route->params.at("id"), "123");
    }

    TEST(DynamicRouteTest, StaticRouteTakesPrecedence) {
        Router router;

        auto added_param = router.add(http::Method::GET, "/user/:id", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added_param.has_value());

        auto added_static = router.add(http::Method::GET, "/user/me", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added_static.has_value());

        auto route = router.get(http::Method::GET, "/user/me");

        ASSERT_TRUE(route.has_value());
        EXPECT_EQ(route->path, "/user/me");
    }

    TEST(DynamicRouteTest, FallsBackToParamWhenStaticBranchFails) {
        Router router;

        auto added_settings = router.add(http::Method::GET, "/user/me/settings", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added_settings.has_value());

        auto added_posts = router.add(http::Method::GET, "/user/:id/posts", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added_posts.has_value());

        auto route = router.get(http::Method::GET, "/user/me/posts");

        ASSERT_TRUE(route.has_value());
        EXPECT_EQ(route->path, "/user/:id/posts");
    }

    TEST(DynamicRouteTest, EmptySegmentDoesNotMatchParam) {
        Router router;

        auto added = router.add(http::Method::GET, "/user/:id", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added.has_value());

        auto route = router.get(http::Method::GET, "/user/");
        EXPECT_FALSE(route.has_value());
    }

    TEST(DynamicRouteTest, RejectsDuplicateWithDifferentParamName) {
        Router router;

        auto added = router.add(http::Method::GET, "/user/:id", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added.has_value());

        auto result = router.add(http::Method::GET, "/user/:name", [](const http::Request&) {
            return http::Response{};
        });

        EXPECT_FALSE(result.has_value());
    }

    TEST(DynamicRouteTest, RemoveRoute) {
        Router router;

        auto added = router.add(http::Method::GET, "/user/:id", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added.has_value());

        router.remove(http::Method::GET, "/user/:id");

        auto route = router.get(http::Method::GET, "/user/123");
        EXPECT_FALSE(route.has_value());
    }
}
