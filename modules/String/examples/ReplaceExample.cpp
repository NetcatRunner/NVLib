/// @file
/// @brief Replacing substrings with NVLib::String.

#include <NVLib/String/Replace.hpp>

#include <cstddef>
#include <cstdlib>
#include <print>
#include <string>

int main()
{
    namespace Str = NVLib::String;

    // In place, with the number of replacements.
    std::string path = R"(C:\Users\me\file.txt)";
    const std::size_t count = Str::replaceAll(path, "\\", "/");
    std::println("{} ({} replaced)", path, count);   // C:/Users/me/file.txt (3 replaced)

    // An empty replacement removes the matches: Windows line endings to Unix.
    std::string text = "line 1\r\nline 2\r\n";
    Str::replaceAll(text, "\r", "");
    std::print("{}", text);   // line 1 / line 2, without \r

    // A copy: the source is unchanged.
    const std::string greeting = Str::replaceAllCopy("Hello, {name}!", "{name}", "NVLib");
    std::println("{}", greeting);   // Hello, NVLib!

    // Only the first match.
    std::string version = "v1.2.3";
    if (Str::replaceFirst(version, ".", "_"))
        std::println("{}", version);   // v1_2.3

    return EXIT_SUCCESS;
}
