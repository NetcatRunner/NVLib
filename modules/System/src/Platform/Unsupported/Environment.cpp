#include "Platform/Environment.hpp"

#include <optional>
#include <string>
#include <vector>

// No variable is found, and none can be set.

namespace NVLib::System::detail {

    std::optional<std::string> variable(const std::string& /*name*/)
    {
        return std::nullopt;
    }

    bool setVariable(const std::string& /*name*/, const std::string& /*value*/) noexcept
    {
        return false;
    }

    bool unsetVariable(const std::string& /*name*/) noexcept
    {
        return false;
    }

    std::vector<std::string> variables()
    {
        return {};
    }
}
