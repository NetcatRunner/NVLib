/// @file
/// @brief The system calls of Paths.cpp. Private: one implementation per system, in its folder.
#pragma once

#include <expected>
#include <filesystem>
#include <optional>
#include <system_error>

namespace NVLib::System::detail {

    /// A path to the running executable: it may be a symbolic link, or no longer exist.
    [[nodiscard]] std::expected<std::filesystem::path, std::error_code> executableFile();

    enum class UserDirectory { Home, Config, Cache, Data, State };

    /// The folder `directory`, absolute and without a trailing separator, or `std::nullopt` when the user has no home folder.
    [[nodiscard]] std::optional<std::filesystem::path> userDirectory(UserDirectory directory);
}
