/// @file
/// @brief Trimming strings with NVLib::String.

#include <NVLib/String/Split.hpp>
#include <NVLib/String/Trim.hpp>

#include <cstdlib>
#include <print>
#include <string>
#include <string_view>

int main()
{
    namespace Str = NVLib::String;

    // Views: no copy, the source must stay alive.
    const std::string line = "   name = NVLib   ";
    std::println("[{}]", Str::trimView(line));    // [name = NVLib]
    std::println("[{}]", Str::ltrimView(line));   // [name = NVLib   ]
    std::println("[{}]", Str::rtrimView(line));   // [   name = NVLib]

    // Custom characters.
    std::println("{}", Str::trimView("--==title==--", "-="));   // title
    std::println("{}", Str::rtrimView("3.1400", "0"));          // 3.14

    // In place.
    std::string input = "\t  user input \n";
    Str::trim(input);
    std::println("[{}]", input);   // [user input]

    // Copies: safe to keep.
    const std::string key = Str::trimCopy("  key  ");
    std::println("[{}]", key);   // [key]

    // With split: the trimmed values of "key = value" pairs.
    for (const std::string_view pair : Str::split(" a = 1 ; b = 2 ", ";")) {
        const auto parts = Str::split(pair, "=");
        std::println("{} -> {}", Str::trimView(parts.at(0)), Str::trimView(parts.at(1)));   // a -> 1, b -> 2
    }

    return EXIT_SUCCESS;
}
