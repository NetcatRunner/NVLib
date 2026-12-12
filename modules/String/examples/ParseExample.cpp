/// @file
/// @brief Parsing numbers and booleans with NVLib::String.

#include <NVLib/String/Parse.hpp>
#include <NVLib/String/Split.hpp>
#include <NVLib/String/Trim.hpp>

#include <cstdint>
#include <cstdlib>
#include <optional>
#include <print>
#include <string_view>

int main()
{
    namespace Str = NVLib::String;

    // Settings read from text: every value is checked, nothing throws.
    constexpr std::string_view kConfig = "port = 8080; ratio = 0.75; verbose = yes; retries = many";
    for (const std::string_view entry : Str::split(kConfig, ";")) {
        const auto parts = Str::split(entry, "=");
        const std::string_view key = Str::trimView(parts.at(0));
        const std::string_view value = parts.at(1);

        if (key == "port") {
            if (const std::optional<std::uint16_t> port = Str::parseNumber<std::uint16_t>(value))
                std::println("port: {}", *port);   // port: 8080
        } else if (key == "ratio") {
            std::println("ratio: {}", Str::parseNumber<double>(value).value_or(1.0));   // ratio: 0.75
        } else if (key == "verbose") {
            std::println("verbose: {}", Str::parseBool(value).value_or(false));   // verbose: true
        } else if (!Str::parseNumber<int>(value)) {
            std::println("{}: invalid number", key);   // retries: invalid number
        }
    }

    // Other bases, and out-of-range values.
    constexpr int kHexadecimal = 16;
    std::println("{}", Str::parseNumber<int>("0xFF", kHexadecimal).value_or(0));   // 255
    std::println("{}", Str::parseNumber<std::uint8_t>("300").has_value());   // false

    // At compile time.
    static_assert(Str::parseNumber<int>("1010", 2) == Str::parseNumber<int>("10"));

    return EXIT_SUCCESS;
}
