#include "router.h"

#include <ranges>
#include <utility>

namespace router {
    void Router::add(http::Method method, const std::string_view path, Handler handler) {
        Node* current = root.get();

        for (const auto& segment : path | std::views::split('/')) {
            std::string_view key(segment);
            auto it = current->segments.find(key);
            if (it == current->segments.end()) {
                it = current->segments.emplace(std::string(key), std::make_unique<Node>()).first;
            }
            current = it->second.get();
        }

        current->routes[method] = Route{std::string(path), std::move(handler)};
    }

    Result<Route> Router::get(http::Method method, const std::string_view path) const {
        const Node* current = root.get();
        
        for (const auto& segment : path | std::views::split('/')) {
            auto it = current->segments.find(std::string_view(segment));
            if (it == current->segments.end()) {
                return std::unexpected("Route not found");
            }
            current = it->second.get();
        }

        auto it = current->routes.find(method);
        if (it == current->routes.end()) {
            return std::unexpected("Route not found");
        }

        return it->second;
    }

    void Router::remove(http::Method method, const std::string_view path) {
        Node* current = root.get();

        for (const auto& segment : path | std::views::split('/')) {
            auto it = current->segments.find(std::string_view(segment));
            if (it == current->segments.end()) {
                return;
            }
            current = it->second.get();
        }

        current->routes.erase(method);
    }

}  // namespace router