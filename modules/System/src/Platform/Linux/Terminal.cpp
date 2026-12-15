#include "Platform/Terminal.hpp"

#include <NVLib/System/Terminal.hpp>

#include <optional>

#include <sys/ioctl.h>
#include <unistd.h>

namespace NVLib::System::detail {

    namespace {

        /// The file descriptor of `stream`, or -1, which every system call refuses, for a value outside the enumeration.
        int descriptorOf(StandardStream stream) noexcept
        {
            switch (stream) {
                case StandardStream::Input: return STDIN_FILENO;
                case StandardStream::Output: return STDOUT_FILENO;
                case StandardStream::Error: return STDERR_FILENO;
            }
            return -1;
        }

    }

    bool isConsole(StandardStream stream) noexcept
    {
        return ::isatty(descriptorOf(stream)) == 1;
    }

    std::optional<TerminalSize> consoleSize(StandardStream stream) noexcept
    {
        winsize size{};
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg,misc-include-cleaner): the C API; TIOCGWINSZ is in <sys/ioctl.h>
        if (::ioctl(descriptorOf(stream), TIOCGWINSZ, &size) == -1)
            return std::nullopt;
        if (size.ws_col == 0 || size.ws_row == 0)   // a serial line, the console of some CI services
            return std::nullopt;
        return TerminalSize{.columns = size.ws_col, .rows = size.ws_row};
    }
}
