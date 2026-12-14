/// @file
/// @brief Reading, setting and removing the environment variables of the process.
#pragma once

#include <NVLib/System/Export.hpp>
#include <NVLib/String/Parse.hpp>

#include <concepts>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace NVLib::System {

    /// @name Environment variables
    /// A valid name is not empty and holds no `=` or `'\0'`: an invalid name gives `std::nullopt` or `false`.
    /// Implemented on Linux; elsewhere, no variable is found and none can be set.
    /// @warning Not thread-safe, like the C functions beneath: change the environment at startup, before the threads.
    /// @{

    /// The value of `name`, or `std::nullopt` when it is not set; an empty value gives `""`.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::string> getEnv(std::string_view name);

    /// The value of `name` as a number or a `bool`, read by String::parseNumber() or String::parseBool():
    /// `PORT=8080` gives 8080, `DEBUG=yes` gives `true`, `PORT=http` gives `std::nullopt`.
    template <typename T>
        requires String::Number<T> || std::same_as<T, bool>
    [[nodiscard]] std::optional<T> getEnvAs(std::string_view name)
    {
        const std::optional<std::string> value = getEnv(name);
        if (!value)
            return std::nullopt;
        if constexpr (std::same_as<T, bool>)
            return String::parseBool(*value);
        else
            return String::parseNumber<T>(*value);
    }

    /// Sets `name` to `value`, replacing its value; `false` when `value` holds a `'\0'` or the system refuses.
    [[nodiscard]] NVLIB_SYSTEM_API bool setEnv(std::string_view name, std::string_view value);

    /// Removes `name`; `true` also when it was not set.
    [[nodiscard]] NVLIB_SYSTEM_API bool unsetEnv(std::string_view name);

    /// Every variable, sorted by name; `find()` takes a `std::string_view`.
    [[nodiscard]] NVLIB_SYSTEM_API std::map<std::string, std::string, std::less<>> environment();

    /// @}
}
