#include <NVLib/System/Environment.hpp>

#include "Platform/Environment.hpp"

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace NVLib::System {

    namespace {

        bool isValidName(std::string_view name) noexcept
        {
            return !name.empty() && !name.contains('=') && !name.contains('\0');
        }

    }

    std::optional<std::string> getEnv(std::string_view name)
    {
        if (!isValidName(name))
            return std::nullopt;
        return detail::variable(std::string(name));
    }

    bool setEnv(std::string_view name, std::string_view value)
    {
        if (!isValidName(name) || value.contains('\0'))
            return false;
        return detail::setVariable(std::string(name), std::string(value));
    }

    bool unsetEnv(std::string_view name)
    {
        if (!isValidName(name))
            return false;
        return detail::unsetVariable(std::string(name));
    }

    std::map<std::string, std::string, std::less<>> environment()
    {
        std::map<std::string, std::string, std::less<>> variables;
        for (const std::string_view line : detail::variables()) {
            const std::size_t equals = line.find('=');
            if (equals != std::string_view::npos && equals != 0)
                variables.emplace(line.substr(0, equals), line.substr(equals + 1));   // a duplicate keeps its first value, like getenv()
        }
        return variables;
    }
}
