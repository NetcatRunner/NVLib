/// @file
/// @brief The memory of the machine and of the process, in bytes.
#pragma once

#include <NVLib/System/Export.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace NVLib::System {

    /// The memory of this process, in bytes.
    struct ProcessMemory final {
        std::uint64_t resident = 0;       ///< In RAM now.
        std::uint64_t peakResident = 0;   ///< The most in RAM since the process started.
    };

    /// @name Memory
    /// In bytes, read at each call. Implemented on Linux; elsewhere, gives `std::nullopt`.
    /// @{

    /// The RAM of the machine, not the limit of a container.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::uint64_t> totalMemory();

    /// The RAM that programs can still use without swapping: free, or used by a cache that the system can empty.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::uint64_t> availableMemory();

    /// The memory of this process, now and at its peak.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<ProcessMemory> processMemory();

    /// The size of a memory page: 4096 on x86-64, up to 65536 on ARM; 4096 when unknown.
    [[nodiscard]] NVLIB_SYSTEM_API std::size_t pageSize() noexcept;

    /// @}
}
