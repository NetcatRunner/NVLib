#include <NVLib/System/Cpu.hpp>

#include "Platform/Cpu.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <thread>

namespace NVLib::System {

    std::size_t cpuCount() noexcept
    {
        return std::max<std::size_t>(std::thread::hardware_concurrency(), 1);   // 0 when unknown
    }

    std::size_t availableCpuCount()
    {
        const std::size_t count = cpuCount();
        return std::clamp<std::size_t>(detail::allowedCpuCount().value_or(count), 1, count);
    }

    std::optional<std::size_t> physicalCoreCount()
    {
        return detail::coreCount();
    }

    std::optional<std::string> cpuName()
    {
        return detail::processorName();
    }
}
