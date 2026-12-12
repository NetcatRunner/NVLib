/// @file
/// @brief Classifying and converting characters with NVLib::String.

#include <NVLib/String/Char.hpp>

#include <cstdlib>
#include <print>
#include <string>
#include <string_view>

int main()
{
    namespace Str = NVLib::String;

    // Classify: the counts of a string.
    constexpr std::string_view kText = "NVLib 0.1, C++23!";
    int letters = 0;
    int digits = 0;
    int spaces = 0;
    for (const char c : kText) {
        letters += Str::isAlpha(c) ? 1 : 0;
        digits += Str::isDigit(c) ? 1 : 0;
        spaces += Str::isSpace(c) ? 1 : 0;
    }
    std::println("{} letters, {} digits, {} spaces", letters, digits, spaces);   // 6 letters, 4 digits, 2 spaces

    // Convert: one character at a time.
    std::string shout(kText);
    for (char& c : shout)
        c = Str::toUpper(c);
    std::println("{}", shout);   // NVLIB 0.1, C++23!

    // At compile time.
    static_assert(Str::isHexDigit('F') && Str::toLower('Q') == 'q');

    return EXIT_SUCCESS;
}
