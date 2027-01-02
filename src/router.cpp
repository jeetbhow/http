#include "router.h"

#include <ranges>
#include <utility>
#include <vector>

namespace router {
    Result<void> Router::add(http::Method method, const std::string_view path, Handler handler) {
        Node* node = &root_;

        for (const auto segment : split(path)) {
            Node* next = child(*node, segment);
            if (!next) {
                auto& slot = is_param(segment) ? node->param : node->segments[std::string(segment)];
                slot = std::make_unique<Node>();
                next = slot.get();
            }
            node = next;
        }

        if (node->routes.contains(method)) {
            return std::unexpected("Route already exists");
        }

        node->routes.emplace(method, Route{std::string(path), std::move(handler)});
        return {};
    }

    Result<Route> Router::get(http::Method method, const std::string_view path) const {
        const auto segments = split(path);
        const Route* match = find(root_, method, segments);
        if (!match) {
            return std::unexpected("Route not found");
        }

        // The stored route only knows its pattern (e.g. "/user/:id"), so walk the pattern and the request path side by side
        // and save each `:name` segment's actual value in `params`. This fills in a copy, leaving the stored route untouched.
        Route route = *match;
        for (const auto& [pattern, value] : std::views::zip(split(route.path), segments)) {
            if (is_param(pattern)) {
                route.params.insert_or_assign(std::string(pattern.substr(1)), std::string(value));
            }
        }

        return route;
    }

    void Router::remove(http::Method method, const std::string_view path) {
        Node* node = &root_;

        for (const auto segment : split(path)) {
            node = child(*node, segment);
            if (!node) {
                return;
            }
        }

        node->routes.erase(method);
    }

    std::vector<std::string_view> Router::split(const std::string_view path) {
        std::vector<std::string_view> segments;
        for (const auto& segment : path | std::views::split('/')) {
            segments.emplace_back(segment);
        }
        return segments;
    }

    bool Router::is_param(const std::string_view segment) {
        return segment.starts_with(':');
    }

    Node* Router::child(const Node& node, const std::string_view key) {
        if (is_param(key)) {
            return node.param.get();
        }

        auto it = node.segments.find(key);
        return it == node.segments.end() ? nullptr : it->second.get();
    }

    const Route* Router::find(const Node& node, http::Method method, std::span<const std::string_view> segments) {
        if (segments.empty()) {
            auto it = node.routes.find(method);
            return it == node.routes.end() ? nullptr : &it->second;
        }

        const auto rest = segments.subspan(1);

        auto it = node.segments.find(segments.front());
        if (it != node.segments.end()) {
            if (const Route* route = find(*it->second, method, rest)) {
                return route;
            }
        }

        if (node.param && !segments.front().empty()) {
            return find(*node.param, method, rest);
        }

        return nullptr;
    }

}  // namespace router