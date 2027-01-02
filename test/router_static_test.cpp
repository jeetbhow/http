#include <gtest/gtest.h>

#include "router.h"

namespace router {
    TEST(StaticRouteTest, GetSingleRoute) {
        Router router;

        auto added = router.add(http::Method::GET, "/test", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added.has_value());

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

        auto added = router.add(http::Method::GET, "/test", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added.has_value());

        router.remove(http::Method::GET, "/test");

        auto route = router.get(http::Method::GET, "/test");
        EXPECT_FALSE(route.has_value());
    }

    TEST(StaticRouteTest, GetWithUnregisteredMethod) {
        Router router;

        auto added = router.add(http::Method::GET, "/test", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added.has_value());

        auto route = router.get(http::Method::POST, "/test");
        EXPECT_FALSE(route.has_value());
    }

    TEST(StaticRouteTest, MultipleMethodsOnSamePath) {
        Router router;

        auto added_get = router.add(http::Method::GET, "/test", [](const http::Request&) {
            return http::Response{200, {}, {}};
        });
        ASSERT_TRUE(added_get.has_value());

        auto added_post = router.add(http::Method::POST, "/test", [](const http::Request&) {
            return http::Response{201, {}, {}};
        });
        ASSERT_TRUE(added_post.has_value());

        auto get_route = router.get(http::Method::GET, "/test");
        auto post_route = router.get(http::Method::POST, "/test");

        ASSERT_TRUE(get_route.has_value());
        ASSERT_TRUE(post_route.has_value());
        EXPECT_EQ(get_route->handler(http::Request{}).status, 200);
        EXPECT_EQ(post_route->handler(http::Request{}).status, 201);
    }

    TEST(StaticRouteTest, RoutesWithSharedPrefix) {
        Router router;

        auto added_list = router.add(http::Method::GET, "/users/list", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added_list.has_value());

        auto added_search = router.add(http::Method::GET, "/users/search", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added_search.has_value());

        auto list = router.get(http::Method::GET, "/users/list");
        auto search = router.get(http::Method::GET, "/users/search");

        ASSERT_TRUE(list.has_value());
        ASSERT_TRUE(search.has_value());
        EXPECT_EQ(list->path, "/users/list");
        EXPECT_EQ(search->path, "/users/search");
    }

    TEST(StaticRouteTest, GetPrefixOfRegisteredRoute) {
        Router router;

        auto added = router.add(http::Method::GET, "/users/list", [](const http::Request&) {
            return http::Response{};
        });
        ASSERT_TRUE(added.has_value());

        auto route = router.get(http::Method::GET, "/users");
        EXPECT_FALSE(route.has_value());
    }
}
