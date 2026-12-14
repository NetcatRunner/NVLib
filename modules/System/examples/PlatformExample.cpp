/// @file
/// @brief The operating system and the processor the code is compiled for, with NVLib::System.

#include <NVLib/System/Platform.hpp>

#include <cstdlib>
#include <print>

namespace System = NVLib::System;

int main()
{
    // The platform of the build, by name.
    std::println("{} on {}", System::toString(System::kOperatingSystem), System::toString(System::kArchitecture));   // e.g. Linux on x86-64
    std::println("POSIX: {}", System::kIsPosix);   // e.g. POSIX: true

    // Portable code without #if: the choice is made at compile time.
    if constexpr (System::kOperatingSystem == System::OperatingSystem::Windows)
        std::println("settings in %APPDATA%");
    else
        std::println("settings in ~/.config");   // e.g. settings in ~/.config

    return EXIT_SUCCESS;
}
