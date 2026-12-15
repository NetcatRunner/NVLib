/// @file
/// @brief The system calls of Environment.cpp. Private: one implementation per system, in its folder.
#pragma once

#include <optional>
#include <string>
#include <vector>

namespace NVLib::System::detail {

    // Not thread-safe, like the C functions beneath, which need the final '\0' of a `std::string`.

    /// The value of the variable `name`, or `std::nullopt` when it is not set.
    [[nodiscard]] std::optional<std::string> variable(const std::string& name);

    /// Sets the variable `name` to `value`; `false` when the system refuses.
    [[nodiscard]] bool setVariable(const std::string& name, const std::string& value) noexcept;

    /// Removes the variable `name`; `true` also when it was not set.
    [[nodiscard]] bool unsetVariable(const std::string& name) noexcept;

    /// Every variable, as `NAME=value`.
    [[nodiscard]] std::vector<std::string> variables();
}
