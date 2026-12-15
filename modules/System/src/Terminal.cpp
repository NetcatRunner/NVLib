#include <NVLib/System/Terminal.hpp>

#include "Platform/Terminal.hpp"

#include <NVLib/System/Environment.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace NVLib::System {

    namespace {

        /// The value of the variable `name`, or `""` when it is not set.
        std::string valueOf(std::string_view name)
        {
            return getEnv(name).value_or("");
        }

        /// Whether the variable `name` asks for colors: `1`, `true`…, anything but `0`.
        bool forcesColor(std::string_view name)
        {
            const std::string value = valueOf(name);
            return !value.empty() && value != "0";
        }

    }

    bool isTerminal(StandardStream stream) noexcept
    {
        return detail::isConsole(stream);
    }

    std::optional<TerminalSize> terminalSize(StandardStream stream) noexcept
    {
        return detail::consoleSize(stream);
    }

    bool supportsColor(StandardStream stream)
    {
        if (!valueOf("NO_COLOR").empty())   // whatever its value: no-color.org
            return false;
        if (forcesColor("FORCE_COLOR") || forcesColor("CLICOLOR_FORCE"))
            return true;
        return isTerminal(stream) && valueOf("TERM") != "dumb";
    }
}
