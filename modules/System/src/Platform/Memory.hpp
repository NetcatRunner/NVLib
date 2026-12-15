/// @file
/// @brief The system calls of Memory.cpp. Private: one implementation per system, in its folder.
#pragma once

#include <NVLib/System/Memory.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace NVLib::System::detail {

    // `std::nullopt` when unknown.

    /// The RAM of the machine.
    [[nodiscard]] std::optional<std::uint64_t> totalBytes();

    /// The RAM that programs can still use without swapping.
    [[nodiscard]] std::optional<std::uint64_t> availableBytes();

    /// The memory of this process.
    [[nodiscard]] std::optional<ProcessMemory> processBytes();

    /// The size of a memory page.
    [[nodiscard]] std::optional<std::size_t> pageBytes() noexcept;
}
