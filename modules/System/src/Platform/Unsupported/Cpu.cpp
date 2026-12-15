#include "Platform/Cpu.hpp"

#include <cstddef>
#include <optional>
#include <string>

namespace NVLib::System::detail {

    std::optional<std::size_t> allowedCpuCount()
    {
        return std::nullopt;
    }

    std::optional<std::size_t> coreCount()
    {
        return std::nullopt;
    }

    std::optional<std::string> processorName()
    {
        return std::nullopt;
    }
}
