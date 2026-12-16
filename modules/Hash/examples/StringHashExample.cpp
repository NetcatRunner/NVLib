/// @file
/// @brief Looking up text in a table of strings, without building a string, with NVLib::Hash.

#include <NVLib/Hash/StringHash.hpp>

#include <cstdlib>
#include <functional>
#include <print>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace Hash = NVLib::Hash;

namespace {

    /// A table keyed by text: the alias to write once in a project.
    template <typename T>
    using StringMap = std::unordered_map<std::string, T, Hash::StringHash, std::equal_to<>>;

}

int main()
{
    // The routes of a server, found with a piece of the request: no std::string, no allocation.
    StringMap<int> routes = {{"/users", 1}, {"/orders", 2}};
    for (const std::string_view request : {"GET /users", "GET /orders", "GET /admin"}) {
        const auto route = routes.find(request.substr(request.find('/')));
        if (route != routes.end())
            std::println("{}: handler {}", request, route->second);   // GET /users: handler 1, then GET /orders: handler 2
        else
            std::println("{}: not found", request);   // GET /admin: not found
    }

    // erase() wants a std::string, or the iterator of find().
    if (const auto route = routes.find("/orders"); route != routes.end())
        routes.erase(route);
    std::println("{}", routes.contains("/orders"));   // false

    // A set of words.
    const std::unordered_set<std::string, Hash::StringHash, std::equal_to<>> keywords = {"if", "else", "for"};
    const std::string_view code = "for (;;)";
    std::println("{}", keywords.contains(code.substr(0, 3)));   // true

    return EXIT_SUCCESS;
}
