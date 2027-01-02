#pragma once

#include <expected>
#include <functional>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "http.h"

namespace router {
    template <typename T>
    using Result = std::expected<T, std::string>;

    using Handler = std::function<http::Response(const http::Request&)>;

    struct Route {
        std::string path;
        Handler handler;
        std::unordered_map<std::string, std::string> params = {};
    };

    struct Node {
        std::map<std::string, std::unique_ptr<Node>, std::less<>> segments;
        std::map<http::Method, Route> routes;
        std::unique_ptr<Node> param = nullptr;
    };

    class Router {
    public:
        Result<void> add(http::Method method, const std::string_view path, Handler handler);
        Result<Route> get(http::Method method, const std::string_view path) const;
        void remove(http::Method method, const std::string_view path);

    private:
        static std::vector<std::string_view> split(const std::string_view path);
        static bool is_param(const std::string_view segment);
        static Node* child(const Node& node, const std::string_view key);

        static const Route* find(const Node& node, http::Method method, std::span<const std::string_view> segments);

        Node root_;
    };

}  // namespace router
