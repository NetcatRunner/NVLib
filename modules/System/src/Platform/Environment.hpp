/// @file
/// @brief The environment variables, as the system holds them. Private to the module: one implementation per system, in
/// the folder of its name.
#pragma once

#include <optional>
#include <string>
#include <vector>

namespace NVLib::System::detail {

    // The names and the values are `std::string`s, since the C functions need their final '\0'. Not thread-safe: see the
    // @warning of <NVLib/System/Environment.hpp>.

    /// The value of the variable `name`, or `std::nullopt` when it is not set.
    [[nodiscard]] std::optional<std::string> variable(const std::string& name);

    /// Sets the variable `name` to `value`, replacing its value; `false` when the system refuses.
    [[nodiscard]] bool setVariable(const std::string& name, const std::string& value) noexcept;

    /// Removes the variable `name`; `true` also when it was not set.
    [[nodiscard]] bool unsetVariable(const std::string& name) noexcept;

    /// Every variable, as `NAME=value`.
    [[nodiscard]] std::vector<std::string> variables();
}
