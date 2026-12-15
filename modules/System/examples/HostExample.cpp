/// @file
/// @brief Describing the machine in a log or a bug report, with NVLib::System.

#include <NVLib/System/Host.hpp>
#include <NVLib/System/Platform.hpp>

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <print>
#include <system_error>

namespace System = NVLib::System;

int main()
{
    // The first line of a log.
    std::println("running on {}, kernel {}, {}", System::osName().value_or("an unknown system"), System::kernelVersion().value_or("unknown"),
                 System::toString(System::machineArchitecture()));   // e.g. running on Ubuntu 24.04.1 LTS, kernel 6.8.0-49-generic, x86-64
    std::println("{}@{}", System::userName().value_or("?"), System::hostName().value_or("?"));   // e.g. ci@build-01

    // The uptime, in any unit of std::chrono.
    if (const auto uptime = System::uptime())
        std::println("up for {}", std::chrono::floor<std::chrono::hours>(*uptime));   // e.g. up for 26h

    // The free disk space: the standard library already gives it, without an exception.
    constexpr std::uintmax_t kGibibyte = 1 << 30;
    std::error_code error;
    const std::filesystem::space_info disk = std::filesystem::space(".", error);
    if (!error)
        std::println("{} GiB free", disk.available / kGibibyte);   // e.g. 845 GiB free

    return EXIT_SUCCESS;
}
