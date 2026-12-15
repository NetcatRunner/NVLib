#include "Platform/Environment.hpp"

#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include <stdlib.h>   // NOLINT(modernize-deprecated-headers): setenv() and unsetenv() are POSIX, in <stdlib.h> only
#include <unistd.h>   // environ

namespace NVLib::System::detail {

    std::optional<std::string> variable(const std::string& name)
    {
        const char* const value = std::getenv(name.c_str());   // NOLINT(concurrency-mt-unsafe): see the header
        if (value == nullptr)
            return std::nullopt;
        return std::string(value);
    }

    bool setVariable(const std::string& name, const std::string& value) noexcept
    {
        constexpr int kOverwrite = 1;
        return ::setenv(name.c_str(), value.c_str(), kOverwrite) == 0;   // NOLINT(concurrency-mt-unsafe): see the header
    }

    bool unsetVariable(const std::string& name) noexcept
    {
        return ::unsetenv(name.c_str()) == 0;   // NOLINT(concurrency-mt-unsafe): see the header
    }

    std::vector<std::string> variables()
    {
        std::vector<std::string> lines;
        if (environ == nullptr)   // after clearenv()
            return lines;
        // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic): environ is a C array ended by a null pointer
        for (const char* const* entry = environ; *entry != nullptr; ++entry)
            lines.emplace_back(*entry);
        return lines;
    }
}
