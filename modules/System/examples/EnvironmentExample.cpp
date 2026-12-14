/// @file
/// @brief Reading, setting and removing environment variables with NVLib::System.

#include <NVLib/System/Environment.hpp>

#include <cstdlib>
#include <print>

namespace System = NVLib::System;

int main()
{
    // A setting with a default, when the variable is not set or not a number.
    constexpr int kDefaultPort = 8080;
    std::println("port: {}", System::getEnvAs<int>("NVLIB_EXAMPLE_PORT").value_or(kDefaultPort));   // port: 8080

    // Set, then read back as a number or a bool.
    if (System::setEnv("NVLIB_EXAMPLE_PORT", "9000") && System::setEnv("NVLIB_EXAMPLE_VERBOSE", "yes")) {
        std::println("port: {}", System::getEnvAs<int>("NVLIB_EXAMPLE_PORT").value_or(kDefaultPort));   // port: 9000
        std::println("verbose: {}", System::getEnvAs<bool>("NVLIB_EXAMPLE_VERBOSE").value_or(false));   // verbose: true
    }

    // An empty value exists; a removed variable does not.
    if (System::setEnv("NVLIB_EXAMPLE_EMPTY", ""))
        std::println("empty: {}", System::getEnv("NVLIB_EXAMPLE_EMPTY").has_value());   // empty: true
    if (System::unsetEnv("NVLIB_EXAMPLE_EMPTY"))
        std::println("removed: {}", System::getEnv("NVLIB_EXAMPLE_EMPTY").has_value());   // removed: false

    // An invalid name is refused.
    std::println("A=B: {}", System::setEnv("A=B", "x"));   // A=B: false

    // Every variable, sorted by name.
    for (const auto& [name, value] : System::environment())
        if (name.starts_with("NVLIB_EXAMPLE_"))
            std::println("{}={}", name, value);   // NVLIB_EXAMPLE_PORT=9000, then NVLIB_EXAMPLE_VERBOSE=yes

    return EXIT_SUCCESS;
}
