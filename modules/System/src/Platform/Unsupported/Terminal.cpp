#include "Platform/Terminal.hpp"

#include <NVLib/System/Terminal.hpp>

#include <optional>

namespace NVLib::System::detail {

    bool isConsole(StandardStream /*stream*/) noexcept
    {
        return false;
    }

    std::optional<TerminalSize> consoleSize(StandardStream /*stream*/) noexcept
    {
        return std::nullopt;
    }
}
