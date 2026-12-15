#include "Platform/Memory.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace NVLib::System::detail {

    std::optional<std::uint64_t> totalBytes()
    {
        return std::nullopt;
    }

    std::optional<std::uint64_t> availableBytes()
    {
        return std::nullopt;
    }

    std::optional<ProcessMemory> processBytes()
    {
        return std::nullopt;
    }

    std::optional<std::size_t> pageBytes() noexcept
    {
        return std::nullopt;
    }
}
