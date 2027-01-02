#include "router.h"

#include <ranges>
#include <utility>
#include <vector>

namespace router {
    Result<void> Router::add(http::Method method, const std::string_view path, Handler handler) {
        Node* root = root_.get();

        for (const auto& segment : path | std::views::split('/')) {
            std::string_view key(segment);

            Node* next = child(*root, key);
            if (!next) {
                auto& slot = key.starts_with(':') ? root->param : root->segments[std::string(key)];
                slot = std::make_unique<Node>();
                next = slot.get();
            }
            root = next;
        }

        if (root->routes.contains(method)) {
            return std::unexpected("Route already exists");
        }

        root->routes.emplace(method, Route{std::string(path), std::move(handler)});
        return {};
    }

    Result<Route> Router::get(http::Method method, const std::string_view path) const {
        std::vector<std::string_view> segments;
        for (const auto& segment : path | std::views::split('/')) {
            segments.emplace_back(segment);
        }

        // `find` backtracks: if the static branch fails, it retries the same segments on the param branch.
        // Splitting once up front lets each attempt take a span of the remaining segments instead of re-splitting the path.
        const Route* match = find(*root_, method, segments);
        if (!match) {
            return std::unexpected("Route not found");
        }

        // The stored route only knows its pattern (e.g. "/user/:id"), so walk the pattern and the request path side by side
        // and save each `:name` segment's actual value in `params`. This fills in a copy, leaving the stored route untouched.
        Route route = *match;
        for (const auto& [pattern, value] : std::views::zip(route.path | std::views::split('/'), segments)) {
            std::string_view key(pattern);
            if (key.starts_with(':')) {
                route.params.insert_or_assign(std::string(key.substr(1)), std::string(value));
            }
        }

        return route;
    }

    void Router::remove(http::Method method, const std::string_view path) {
        Node* root = root_.get();

        for (const auto& segment : path | std::views::split('/')) {
            std::string_view key(segment);
            root = child(*root, key);
            if (!root) {
                return;
            }
        }

        root->routes.erase(method);
    }

    Node* Router::child(const Node& node, const std::string_view key) {
        if (key.starts_with(':')) {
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