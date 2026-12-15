#include <NVLib/System/Memory.hpp>

#include "Platform/Memory.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace NVLib::System {

    std::optional<std::uint64_t> totalMemory()
    {
        return detail::totalBytes();
    }

    std::optional<std::uint64_t> availableMemory()
    {
        return detail::availableBytes();
    }

    std::optional<ProcessMemory> processMemory()
    {
        return detail::processBytes();
    }

    std::size_t pageSize() noexcept
    {
        constexpr std::size_t kUsualSize = 4096;
        return detail::pageBytes().value_or(kUsualSize);
    }
}
