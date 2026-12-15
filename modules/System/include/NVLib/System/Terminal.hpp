/// @file
/// @brief The terminal behind the standard streams: whether there is one, its size and its colors.
#pragma once

#include <NVLib/System/Export.hpp>

#include <cstdint>
#include <optional>

namespace NVLib::System {

    /// A standard stream of the process.
    enum class StandardStream : std::uint8_t {
        Input,    ///< `stdin`.
        Output,   ///< `stdout`.
        Error,    ///< `stderr`.
    };

    /// The size of a terminal, in characters.
    struct TerminalSize final {
        std::uint16_t columns = 0;
        std::uint16_t rows = 0;
    };

    /// @name The terminal
    /// Read at each call: the size, the redirections and the variables can change. Implemented on Linux; elsewhere, no stream
    /// is a terminal.
    /// @{

    /// Whether `stream` is a terminal: not a file, a pipe or `/dev/null`.
    [[nodiscard]] NVLIB_SYSTEM_API bool isTerminal(StandardStream stream) noexcept;

    /// The size of the terminal of `stream`, or `std::nullopt` when it is not a terminal or does not know its size.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<TerminalSize> terminalSize(StandardStream stream = StandardStream::Output) noexcept;

    /// Whether to write colors to `stream`: to a terminal, unless `TERM` is `dumb`. The user decides first: never with
    /// `NO_COLOR`, always with `FORCE_COLOR` or `CLICOLOR_FORCE` (other than `0`), even to a file. An empty variable is ignored.
    /// @warning Not thread-safe, like getEnv().
    [[nodiscard]] NVLIB_SYSTEM_API bool supportsColor(StandardStream stream = StandardStream::Output);

    /// @}
}
