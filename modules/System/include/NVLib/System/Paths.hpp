/// @file
/// @brief The path of the running executable, and the folders of the user.
#pragma once

#include <NVLib/System/Export.hpp>

#include <expected>
#include <filesystem>
#include <optional>
#include <system_error>

namespace NVLib::System {

    /// @name The running executable
    /// The current folder and `argv[0]` do not matter. Not cached: keep the result.
    /// `std::errc::no_such_file_or_directory` when the executable was deleted or replaced since it started, or when `/proc`
    /// is not mounted. Implemented on Linux; elsewhere, gives `std::errc::function_not_supported`.
    /// @{

    /// The absolute path of the executable, symbolic links resolved: `/opt/app/bin/app`.
    [[nodiscard]] NVLIB_SYSTEM_API std::expected<std::filesystem::path, std::error_code> executablePath();

    /// The folder of the executable, to find what is shipped with it: `*executableDirectory() / "assets"`.
    [[nodiscard]] NVLIB_SYSTEM_API std::expected<std::filesystem::path, std::error_code> executableDirectory();

    /// @}

    /// @name The folders of the user
    /// Every program shares them: add the name of yours, `*configDirectory() / "app"`. They are never created, and may not
    /// exist. `std::nullopt` when the user has no home folder. Implemented on Linux, by the XDG Base Directory specification
    /// (an empty or relative variable is ignored); elsewhere, gives `std::nullopt`.
    /// @warning Not thread-safe, like getEnv().
    /// @{

    /// The home folder: `$HOME`, or the one of the password database.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::filesystem::path> homeDirectory();

    /// For settings: `$XDG_CONFIG_HOME`, or `~/.config`.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::filesystem::path> configDirectory();

    /// For files that can be deleted at any time: `$XDG_CACHE_HOME`, or `~/.cache`.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::filesystem::path> cacheDirectory();

    /// For the data of the user: `$XDG_DATA_HOME`, or `~/.local/share`.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::filesystem::path> dataDirectory();

    /// For logs and history: `$XDG_STATE_HOME`, or `~/.local/state`.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::filesystem::path> stateDirectory();

    /// @}
}
