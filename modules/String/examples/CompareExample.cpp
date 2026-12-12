/// @file
/// @brief Searching and comparing strings with NVLib::String.

#include <NVLib/String/Compare.hpp>
#include <NVLib/String/Join.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <print>
#include <string>
#include <string_view>
#include <vector>

int main()
{
    namespace Str = NVLib::String;

    // Case-insensitive checks: file extensions, URL schemes, HTTP headers.
    std::println("{}", Str::endsWithIgnoreCase("Holiday.JPG", ".jpg"));              // true
    std::println("{}", Str::startsWithIgnoreCase("HTTPS://example.com", "https://"));   // true
    std::println("{}", Str::equalsIgnoreCase("Content-Type", "content-type"));       // true

    // Find, ignoring case.
    constexpr std::string_view kLog = "INFO start, Error: disk full, ERROR: retry";
    for (std::size_t at = Str::findIgnoreCase(kLog, "error"); at != std::string_view::npos; at = Str::findIgnoreCase(kLog, "error", at + 1))
        std::println("error at {}", at);   // error at 12, error at 30

    // Sort, ignoring case.
    std::vector<std::string> names = {"charlie", "Alice", "bob", "Dave"};
    std::ranges::sort(names, [](const std::string& a, const std::string& b) { return Str::compareIgnoreCase(a, b) < 0; });
    std::println("{}", Str::join(names, ", "));   // Alice, bob, charlie, Dave

    return EXIT_SUCCESS;
}
