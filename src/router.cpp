#include "router.h"

#include <ranges>

namespace router {
    void Router::add(http::Method method, const std::string_view path, Handler handler) {
        Node* current = root.get();

        for (const auto& segment : path | std::views::split('/')) {
            std::string key(segment.begin(), segment.end());
            if (!current->segments.contains(key)) {
                current->segments[key] = std::make_unique<Node>();
            }
            current = current->segments[key].get();
        }

        current->routes[method] = Route{std::string(path), handler};
    }

    Result<Route> Router::get(http::Method method, const std::string_view path) {
        Node* current = root.get();
        
        for (const auto& segment : path | std::views::split('/')) {
            std::string key(segment.begin(), segment.end());
            if (!current->segments.contains(key)) {
                return std::unexpected("Route not found");
            }
            current = current->segments[key].get();
        }

        if (!current->routes.contains(method)) {
            return std::unexpected("Route not found");
        }

        return current->routes[method];
    }

    void Router::remove(http::Method method, const std::string_view path) {
        Node* current = root.get();

        for (const auto& segment : path | std::views::split('/')) {
            std::string key(segment.begin(), segment.end());
            if (!current->segments.contains(key)) {
                return;
            }
            current = current->segments[key].get();
        }

        current->routes.erase(method);
    }

}  // namespace router