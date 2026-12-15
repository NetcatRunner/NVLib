#include "Platform/Memory.hpp"

#include <NVLib/String/Parse.hpp>
#include <NVLib/String/Split.hpp>
#include <NVLib/System/Memory.hpp>

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <unistd.h>

namespace NVLib::System::detail {

    namespace {

        /// The content of the file `path` of `/proc`, or `""` when it cannot be read.
        std::string fileText(const char* path)
        {
            std::string text;
            std::ifstream file(path);
            std::getline(file, text, '\0');   // to the end: a text holds no '\0'
            return text;
        }

        /// The bytes of the line `name` of `text`, as `MemTotal:  8121768 kB`, or `std::nullopt` when it is missing or invalid.
        std::optional<std::uint64_t> bytesOf(std::string_view text, std::string_view name)
        {
            constexpr std::uint64_t kKilobyte = 1024;

            for (const std::string_view line : String::split(text, "\n")) {
                if (!line.starts_with(name))
                    continue;
                const std::vector<std::string_view> parts = String::split(line.substr(name.size()), " \t");
                if (parts.size() != 2 || parts[1] != "kB")
                    return std::nullopt;
                const auto kilobytes = String::parseNumber<std::uint64_t>(parts[0]);
                if (!kilobytes || *kilobytes > std::numeric_limits<std::uint64_t>::max() / kKilobyte)
                    return std::nullopt;
                return *kilobytes * kKilobyte;
            }
            return std::nullopt;
        }

    }

    std::optional<std::uint64_t> totalBytes()
    {
        return bytesOf(fileText("/proc/meminfo"), "MemTotal:");
    }

    std::optional<std::uint64_t> availableBytes()
    {
        return bytesOf(fileText("/proc/meminfo"), "MemAvailable:");   // not MemFree, near 0 when the system caches files
    }

    std::optional<ProcessMemory> processBytes()
    {
        const std::string status = fileText("/proc/self/status");   // read once: the peak is never under the current value
        const auto resident = bytesOf(status, "VmRSS:");
        const auto peak = bytesOf(status, "VmHWM:");
        if (!resident || !peak)
            return std::nullopt;
        return ProcessMemory{.resident = *resident, .peakResident = *peak};
    }

    std::optional<std::size_t> pageBytes() noexcept
    {
        const auto size = ::sysconf(_SC_PAGESIZE);
        return size > 0 ? std::optional(static_cast<std::size_t>(size)) : std::nullopt;
    }
}
