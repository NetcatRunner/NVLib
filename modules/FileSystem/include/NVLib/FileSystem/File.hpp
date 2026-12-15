/// @file
/// @brief Whole files in one call: read as text or bytes, replaced, appended to, created, or replaced atomically.
#pragma once

#include <NVLib/FileSystem/Export.hpp>

#include <cstddef>
#include <expected>
#include <filesystem>
#include <limits>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace NVLib::FileSystem {

    /// The permissions of a new file by default: `0666` minus the umask, like any tool (`0644` with the usual umask).
    inline constexpr std::filesystem::perms kNewFilePermissions = std::filesystem::perms::owner_read | std::filesystem::perms::owner_write
                                                                | std::filesystem::perms::group_read | std::filesystem::perms::group_write
                                                                | std::filesystem::perms::others_read | std::filesystem::perms::others_write;

    /// @name Reading
    /// The bytes as they are, without newline translation. A file larger than `maxSize` gives `file_too_large`: the limit
    /// for a path that is not trusted (`/dev/zero` never ends). Errors compare with `std::errc`. Implemented on Linux;
    /// elsewhere, every function of this header gives `std::errc::function_not_supported`.
    /// @{

    /// The content of the file `path`, as text.
    [[nodiscard]] NVLIB_FILESYSTEM_API std::expected<std::string, std::error_code> readFile(const std::filesystem::path& path,
                                                                                            std::size_t maxSize = std::numeric_limits<std::size_t>::max());

    /// The content of the file `path`, as bytes.
    [[nodiscard]] NVLIB_FILESYSTEM_API std::expected<std::vector<std::byte>, std::error_code> readFileBytes(
        const std::filesystem::path& path, std::size_t maxSize = std::numeric_limits<std::size_t>::max());

    /// @}

    /// @name Writing
    /// Text or bytes. A missing file is created with `permissions` minus the umask; an existing file keeps its own. The
    /// folder is never created: call `std::filesystem::create_directories()` first.
    /// @{

    /// Replaces the content of the file `path` with `content`.
    /// @warning Not atomic: a crash during the write can leave a partial file; writeFileAtomic() cannot.
    [[nodiscard]] NVLIB_FILESYSTEM_API std::expected<void, std::error_code> writeFile(const std::filesystem::path& path,
                                                                                      std::span<const std::byte> content,
                                                                                      std::filesystem::perms permissions = kNewFilePermissions);

    /// writeFile() for text.
    [[nodiscard]] inline std::expected<void, std::error_code> writeFile(const std::filesystem::path& path, std::string_view content,
                                                                        std::filesystem::perms permissions = kNewFilePermissions)
    {
        return writeFile(path, std::as_bytes(std::span(content)), permissions);
    }

    /// Adds `content` at the end of the file `path`; two writers never overwrite each other.
    [[nodiscard]] NVLIB_FILESYSTEM_API std::expected<void, std::error_code> appendFile(const std::filesystem::path& path,
                                                                                       std::span<const std::byte> content,
                                                                                       std::filesystem::perms permissions = kNewFilePermissions);

    /// appendFile() for text.
    [[nodiscard]] inline std::expected<void, std::error_code> appendFile(const std::filesystem::path& path, std::string_view content,
                                                                         std::filesystem::perms permissions = kNewFilePermissions)
    {
        return appendFile(path, std::as_bytes(std::span(content)), permissions);
    }

    /// Creates the file `path` with `content`, never replacing one: `std::errc::file_exists` when it exists. A failed
    /// write removes the file it created.
    [[nodiscard]] NVLIB_FILESYSTEM_API std::expected<void, std::error_code> createFile(const std::filesystem::path& path,
                                                                                       std::span<const std::byte> content,
                                                                                       std::filesystem::perms permissions = kNewFilePermissions);

    /// createFile() for text.
    [[nodiscard]] inline std::expected<void, std::error_code> createFile(const std::filesystem::path& path, std::string_view content,
                                                                         std::filesystem::perms permissions = kNewFilePermissions)
    {
        return createFile(path, std::as_bytes(std::span(content)), permissions);
    }

    /// Replaces the file `path` with `content` atomically and durably: a reader, or a restart after a crash or a power
    /// loss, finds the old content or the new one, never a mix. The content goes to a temporary in the same folder,
    /// flushed to the disk, then renamed over `path`; an existing file keeps its permissions. On failure, the old file
    /// stays, unless the error comes after the rename (the flush of the folder); only a crash can leave the temporary
    /// (`.name.XXXXXX`) behind.
    [[nodiscard]] NVLIB_FILESYSTEM_API std::expected<void, std::error_code> writeFileAtomic(const std::filesystem::path& path,
                                                                                            std::span<const std::byte> content,
                                                                                            std::filesystem::perms permissions = kNewFilePermissions);

    /// writeFileAtomic() for text.
    [[nodiscard]] inline std::expected<void, std::error_code> writeFileAtomic(const std::filesystem::path& path, std::string_view content,
                                                                              std::filesystem::perms permissions = kNewFilePermissions)
    {
        return writeFileAtomic(path, std::as_bytes(std::span(content)), permissions);
    }

    /// @}
}
