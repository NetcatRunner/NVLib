/// @file
/// @brief The system calls of Terminal.cpp. Private: one implementation per system, in its folder.
#pragma once

#include <NVLib/System/Terminal.hpp>

#include <optional>

namespace NVLib::System::detail {

    /// Whether `stream` is a terminal.
    [[nodiscard]] bool isConsole(StandardStream stream) noexcept;

    /// The size of the terminal of `stream`, never 0, or `std::nullopt` when unknown.
    [[nodiscard]] std::optional<TerminalSize> consoleSize(StandardStream stream) noexcept;
}
