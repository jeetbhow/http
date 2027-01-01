#include <gtest/gtest.h>

#include "router.h"

namespace router {
    TEST(RouterTest, SingleRoute) {
        Router router;
        router.add(http::Method::GET, "/test", [](const http::Request&) {
            return http::Response{};
        });

        auto route = router.get(http::Method::GET, "/test");
        
        ASSERT_TRUE(route.has_value());
        EXPECT_EQ(route->path, "/test");
    }

    TEST(RouterTest, GetNonExistentRoute) {
        Router router;
        auto route = router.get(http::Method::GET, "/nonexistent");
        EXPECT_FALSE(route.has_value());
    }

    TEST(RouterTest, RemoveRoute) {
        Router router;
        router.add(http::Method::GET, "/test", [](const http::Request&) {
            return http::Response{};
        });

        router.remove(http::Method::GET, "/test");

        auto route = router.get(http::Method::GET, "/test");
        EXPECT_FALSE(route.has_value());
    }
}