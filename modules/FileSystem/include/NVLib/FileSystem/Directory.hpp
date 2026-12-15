/// @file
/// @brief Folders: created private from the start, measured, and emptied while kept.
#pragma once

#include <NVLib/FileSystem/Export.hpp>

#include <cstdint>
#include <expected>
#include <filesystem>
#include <system_error>

namespace NVLib::FileSystem {

    /// The permissions of a new folder by default: `0777` minus the umask, like `mkdir` (`0755` with the usual umask).
    inline constexpr std::filesystem::perms kNewDirectoryPermissions = std::filesystem::perms::all;

    /// Creates the folder `path` and its missing parents, each with `permissions` minus the umask: a private folder
    /// (`owner_all`) is never readable by others, not even for an instant. An existing folder is kept as it is;
    /// `std::errc::not_a_directory` when a file is in the way. Implemented on Linux; elsewhere, creating a folder gives
    /// `std::errc::function_not_supported`.
    [[nodiscard]] NVLIB_FILESYSTEM_API std::expected<void, std::error_code> createDirectories(const std::filesystem::path& path,
                                                                                             std::filesystem::perms permissions = kNewDirectoryPermissions);

    /// The total size of the regular files under `folder`, in bytes, without following symbolic links: the size of a cache.
    /// A file or a folder removed meanwhile counts for nothing.
    [[nodiscard]] NVLIB_FILESYSTEM_API std::expected<std::uintmax_t, std::error_code> directorySize(const std::filesystem::path& folder);

    /// Removes everything inside `folder`, without following symbolic links, and keeps the folder itself, with its
    /// permissions and its watchers: the number of files and folders removed.
    [[nodiscard]] NVLIB_FILESYSTEM_API std::expected<std::uintmax_t, std::error_code> clearDirectory(const std::filesystem::path& folder);
}
