#include <gtest/gtest.h>

#include "router.h"

namespace router {
    TEST(StaticRouteTest, GetSingleRoute) {
        Router router;
        router.add(http::Method::GET, "/test", [](const http::Request&) {
            return http::Response{};
        });

        auto route = router.get(http::Method::GET, "/test");
        
        ASSERT_TRUE(route.has_value());
        EXPECT_EQ(route->path, "/test");
    }

    TEST(StaticRouteTest, GetNonExistentRoute) {
        Router router;
        auto route = router.get(http::Method::GET, "/nonexistent");
        EXPECT_FALSE(route.has_value());
    }

    TEST(StaticRouteTest, RemoveRoute) {
        Router router;
        router.add(http::Method::GET, "/test", [](const http::Request&) {
            return http::Response{};
        });

        router.remove(http::Method::GET, "/test");

        auto route = router.get(http::Method::GET, "/test");
        EXPECT_FALSE(route.has_value());
    }

    TEST(StaticRouteTest, GetWithUnregisteredMethod) {
        Router router;
        router.add(http::Method::GET, "/test", [](const http::Request&) {
            return http::Response{};
        });

        auto route = router.get(http::Method::POST, "/test");
        EXPECT_FALSE(route.has_value());
    }

    TEST(StaticRouteTest, MultipleMethodsOnSamePath) {
        Router router;
        router.add(http::Method::GET, "/test", [](const http::Request&) {
            return http::Response{200, {}, {}};
        });
        router.add(http::Method::POST, "/test", [](const http::Request&) {
            return http::Response{201, {}, {}};
        });

        auto get_route = router.get(http::Method::GET, "/test");
        auto post_route = router.get(http::Method::POST, "/test");

        ASSERT_TRUE(get_route.has_value());
        ASSERT_TRUE(post_route.has_value());
        EXPECT_EQ(get_route->handler(http::Request{}).status, 200);
        EXPECT_EQ(post_route->handler(http::Request{}).status, 201);
    }

    TEST(StaticRouteTest, RoutesWithSharedPrefix) {
        Router router;
        router.add(http::Method::GET, "/users/list", [](const http::Request&) {
            return http::Response{};
        });
        router.add(http::Method::GET, "/users/search", [](const http::Request&) {
            return http::Response{};
        });

        auto list = router.get(http::Method::GET, "/users/list");
        auto search = router.get(http::Method::GET, "/users/search");

        ASSERT_TRUE(list.has_value());
        ASSERT_TRUE(search.has_value());
        EXPECT_EQ(list->path, "/users/list");
        EXPECT_EQ(search->path, "/users/search");
    }

    TEST(StaticRouteTest, GetPrefixOfRegisteredRoute) {
        Router router;
        router.add(http::Method::GET, "/users/list", [](const http::Request&) {
            return http::Response{};
        });

        auto route = router.get(http::Method::GET, "/users");
        EXPECT_FALSE(route.has_value());
    }
}
