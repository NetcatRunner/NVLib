/// @file
/// @brief Sizing a cache, and reporting the memory of a run, with NVLib::System.

#include <NVLib/System/Memory.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <print>

namespace System = NVLib::System;

int main()
{
    constexpr std::uint64_t kMebibyte = 1 << 20;
    constexpr std::uint64_t kLargestCache = 512 * kMebibyte;

    // A cache that takes a quarter of the memory still available, up to 512 MiB, and 64 MiB when it is unknown.
    const std::uint64_t available = System::availableMemory().value_or(256 * kMebibyte);
    std::println("cache: {} MiB", std::min(available / 4, kLargestCache) / kMebibyte);   // e.g. cache: 512 MiB

    // The machine, for a log or a bug report.
    if (const auto total = System::totalMemory())
        std::println("RAM: {} MiB", *total / kMebibyte);   // e.g. RAM: 7931 MiB
    std::println("page: {} bytes", System::pageSize());    // e.g. page: 4096 bytes

    // The cost of the run, at its end.
    if (const auto memory = System::processMemory())
        std::println("peak: {} MiB", memory->peakResident / kMebibyte);   // e.g. peak: 3 MiB

    return EXIT_SUCCESS;
}
