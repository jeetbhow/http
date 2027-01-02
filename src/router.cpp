#include "router.h"

#include <ranges>
#include <utility>
#include <vector>

namespace router {
    Result<void> Router::add(http::Method method, const std::string_view path, Handler handler) {
        Node* current = root.get();

        for (const auto& segment : path | std::views::split('/')) {
            std::string_view key(segment);

            if (key.starts_with(':')) {
                if (!current->param) {
                    current->param = std::make_unique<Node>();
                }
                current = current->param.get();
                continue;
            }

            auto it = current->segments.find(key);
            if (it == current->segments.end()) {
                it = current->segments.emplace(std::string(key), std::make_unique<Node>()).first;
            }
            current = it->second.get();
        }

        if (current->routes.contains(method)) {
            return std::unexpected("Route already exists");
        }

        current->routes.emplace(method, Route{std::string(path), std::move(handler)});
        return {};
    }

    Result<Route> Router::get(http::Method method, const std::string_view path) const {
        std::vector<std::string_view> segments;
        for (const auto& segment : path | std::views::split('/')) {
            segments.emplace_back(segment);
        }

        const Route* match = find(*root, method, segments);
        if (!match) {
            return std::unexpected("Route not found");
        }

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
        Node* current = root.get();

        for (const auto& segment : path | std::views::split('/')) {
            std::string_view key(segment);

            if (key.starts_with(':')) {
                if (!current->param) {
                    return;
                }
                current = current->param.get();
                continue;
            }

            auto it = current->segments.find(key);
            if (it == current->segments.end()) {
                return;
            }
            current = it->second.get();
        }

        current->routes.erase(method);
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