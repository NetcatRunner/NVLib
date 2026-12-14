#include <NVLib/System/Environment.hpp>

#include <cstddef>
#include <cstdlib>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>

#if defined(__linux__)
#include <stdlib.h>   // NOLINT(modernize-deprecated-headers): setenv() and unsetenv() are POSIX, in <stdlib.h> only
#include <unistd.h>   // environ
#endif

// The C functions need a '\0' at the end of the name and the value: they are copied into std::strings.
// They are not thread-safe: see the @warning of the header.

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
#if defined(__linux__)
        const std::string cName(name);
        const char* const value = std::getenv(cName.c_str());   // NOLINT(concurrency-mt-unsafe): see the header
        if (value == nullptr)
            return std::nullopt;
        return std::string(value);
#else
        return std::nullopt;
#endif
    }

    bool setEnv(std::string_view name, std::string_view value)
    {
        if (!isValidName(name) || value.contains('\0'))
            return false;
#if defined(__linux__)
        constexpr int kOverwrite = 1;
        const std::string cName(name);
        const std::string cValue(value);
        return ::setenv(cName.c_str(), cValue.c_str(), kOverwrite) == 0;   // NOLINT(concurrency-mt-unsafe): see the header
#else
        return false;
#endif
    }

    bool unsetEnv(std::string_view name)
    {
        if (!isValidName(name))
            return false;
#if defined(__linux__)
        const std::string cName(name);
        return ::unsetenv(cName.c_str()) == 0;   // NOLINT(concurrency-mt-unsafe): see the header
#else
        return false;
#endif
    }

    std::map<std::string, std::string, std::less<>> environment()
    {
        std::map<std::string, std::string, std::less<>> variables;
#if defined(__linux__)
        if (environ == nullptr)   // after clearenv()
            return variables;
        // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic): environ is a C array ended by a null pointer
        for (const char* const* entry = environ; *entry != nullptr; ++entry) {
            const std::string_view line = *entry;
            const std::size_t equals = line.find('=');
            if (equals != std::string_view::npos && equals != 0)
                variables.emplace(line.substr(0, equals), line.substr(equals + 1));   // a duplicate keeps its first value, like getenv()
        }
#endif
        return variables;
    }
}
