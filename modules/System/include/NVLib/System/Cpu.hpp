/// @file
/// @brief The processor: its CPUs, its cores and its name.
#pragma once

#include <NVLib/System/Export.hpp>

#include <cstddef>
#include <optional>
#include <string>

namespace NVLib::System {

    /// @name The processor
    /// Read at each call: a CPU can go offline, and the limits of the process can change. Implemented on Linux; elsewhere,
    /// availableCpuCount() gives cpuCount(), and physicalCoreCount() and cpuName() give `std::nullopt`.
    /// @{

    /// The logical CPUs of the machine, hyper-threads included; 1 when unknown.
    [[nodiscard]] NVLIB_SYSTEM_API std::size_t cpuCount() noexcept;

    /// The logical CPUs this process may use, from 1 to cpuCount(): the size of a thread pool. Follows the CPU affinity
    /// (`taskset`) and the cgroup v2 quota, rounded up: `docker run --cpus=1.5` gives 2. A cgroup v1 quota is not read.
    [[nodiscard]] NVLIB_SYSTEM_API std::size_t availableCpuCount();

    /// The physical cores of the machine, or `std::nullopt` when unknown, as in some virtual machines.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::size_t> physicalCoreCount();

    /// The name of the processor, `"Intel(R) Core(TM) Ultra 9 185H"`, or `std::nullopt` when unknown, as on many ARM boards.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::string> cpuName();

    /// @}
}
