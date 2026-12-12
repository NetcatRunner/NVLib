/// @file
/// @brief Splitting strings with NVLib::String.

#include <NVLib/String/Join.hpp>
#include <NVLib/String/Split.hpp>

#include <cstdlib>
#include <print>
#include <string>
#include <string_view>
#include <vector>

int main()
{
    namespace Str = NVLib::String;

    // Views: no copy, the source must stay alive.
    const std::string csv = "alpha, beta,,gamma";
    const std::vector<std::string_view> fields = Str::split(csv, ", ");
    std::println("{} fields: {}", fields.size(), Str::join(fields, " | "));   // 3 fields: alpha | beta | gamma

    // Strings: safe to keep.
    const std::vector<std::string> path = Str::splitString("/usr/local/bin", "/");
    std::println("{}", Str::join(path, " > "));   // usr > local > bin

    // Quotes keep the delimiters inside a part.
    const std::vector<std::string> command = Str::splitQuoted(R"(copy "my file.txt" backup/)", " ");
    for (const std::string& argument : command)
        std::println("[{}]", argument);   // [copy] [my file.txt] [backup/]

    return EXIT_SUCCESS;
}
