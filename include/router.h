#pragma once

#include <expected>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>

#include "http.h"

namespace router {
    template <typename T>
    using Result = std::expected<T, std::string>;

    using Handler = std::function<http::Response(const http::Request&)>;

    struct Route {
        std::string path;
        Handler handler;
    };

    struct Node {
        std::map<std::string, std::unique_ptr<Node>, std::less<>> segments;
        std::map<http::Method, Route> routes;
    };

    class Router {
    public:
        Router() : root(std::make_unique<Node>()) {}

        void add(http::Method method, const std::string_view path, Handler handler);
        
        // Returns a copy of the route matching the given method and path.
        Result<Route> get(http::Method method, const std::string_view path) const;

        void remove(http::Method method, const std::string_view path);

    private:
        std::unique_ptr<Node> root;
    };

}  // namespace router
