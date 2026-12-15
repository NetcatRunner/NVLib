/// @file
/// @brief The system calls of Cpu.cpp. Private: one implementation per system, in its folder.
#pragma once

#include <cstddef>
#include <optional>
#include <string>

namespace NVLib::System::detail {

    /// The logical CPUs that the limits of the process allow, or `std::nullopt` when there is no limit.
    [[nodiscard]] std::optional<std::size_t> allowedCpuCount();

    /// The physical cores, or `std::nullopt` when unknown.
    [[nodiscard]] std::optional<std::size_t> coreCount();

    /// The name of the processor, or `std::nullopt` when unknown.
    [[nodiscard]] std::optional<std::string> processorName();
}
