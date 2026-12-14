/// @file
/// @brief Reading and writing whole files, as text or bytes: replaced, appended to, created, or replaced atomically.
#pragma once

#include <NVLib/System/Export.hpp>

#include <cstddef>
#include <expected>
#include <filesystem>
#include <limits>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace NVLib::System {

    /// The permissions of a new file when none are given: `0666`, minus the umask, like any tool (`0644` with the usual umask).
    inline constexpr std::filesystem::perms kNewFilePermissions = std::filesystem::perms::owner_read | std::filesystem::perms::owner_write
                                                                | std::filesystem::perms::group_read | std::filesystem::perms::group_write
                                                                | std::filesystem::perms::others_read | std::filesystem::perms::others_write;

    /// @name Reading
    /// The bytes as they are: no newline translation, no encoding, a `'\0'` stays. A file whose size is unknown (`/proc`,
    /// a pipe) or that grows meanwhile is read to its end. A file of more than `maxSize` bytes gives `file_too_large`, without
    /// being read when its size is known: the limit for a path that is not trusted (`/dev/zero` never ends).
    /// An error compares with `std::errc`: `no_such_file_or_directory`, `is_a_directory`, `permission_denied`...
    /// Implemented on Linux; elsewhere, every function of this header gives `std::errc::function_not_supported`.
    /// @{

    /// The content of the file `path`, as a string.
    [[nodiscard]] NVLIB_SYSTEM_API std::expected<std::string, std::error_code> readFile(const std::filesystem::path& path,
                                                                                        std::size_t maxSize = std::numeric_limits<std::size_t>::max());

    /// The content of the file `path`, as bytes.
    [[nodiscard]] NVLIB_SYSTEM_API std::expected<std::vector<std::byte>, std::error_code> readFileBytes(
        const std::filesystem::path& path, std::size_t maxSize = std::numeric_limits<std::size_t>::max());

    /// @}

    /// @name Writing
    /// Text or bytes. A file that does not exist is created with `permissions` minus the umask: a secret created with
    /// `owner_read | owner_write` is never readable by others, not even for an instant. An existing file keeps its own
    /// permissions. The folder is never created: `no_such_file_or_directory`, so call `std::filesystem::create_directories()` first.
    /// @{

    /// Replaces the content of the file `path` with the bytes `content`.
    /// @warning Not atomic: a crash during the write can leave a partial file. writeFileAtomic() cannot.
    [[nodiscard]] NVLIB_SYSTEM_API std::expected<void, std::error_code> writeFile(const std::filesystem::path& path, std::span<const std::byte> content,
                                                                                  std::filesystem::perms permissions = kNewFilePermissions);

    /// Replaces the content of the file `path` with the text `content`, like writeFile() for bytes.
    [[nodiscard]] inline std::expected<void, std::error_code> writeFile(const std::filesystem::path& path, std::string_view content,
                                                                        std::filesystem::perms permissions = kNewFilePermissions)
    {
        return writeFile(path, std::as_bytes(std::span(content)), permissions);
    }

    /// Adds the bytes `content` at the end of the file `path`: every write lands at the end, so two writers never overwrite each other.
    [[nodiscard]] NVLIB_SYSTEM_API std::expected<void, std::error_code> appendFile(const std::filesystem::path& path, std::span<const std::byte> content,
                                                                                   std::filesystem::perms permissions = kNewFilePermissions);

    /// Adds the text `content` at the end of the file `path`, like appendFile() for bytes.
    [[nodiscard]] inline std::expected<void, std::error_code> appendFile(const std::filesystem::path& path, std::string_view content,
                                                                         std::filesystem::perms permissions = kNewFilePermissions)
    {
        return appendFile(path, std::as_bytes(std::span(content)), permissions);
    }

    /// Creates the file `path` with the bytes `content`, and never replaces one: `std::errc::file_exists` when it exists,
    /// for a lock file or a user's data.
    [[nodiscard]] NVLIB_SYSTEM_API std::expected<void, std::error_code> createFile(const std::filesystem::path& path, std::span<const std::byte> content,
                                                                                   std::filesystem::perms permissions = kNewFilePermissions);

    /// Creates the file `path` with the text `content`, like createFile() for bytes.
    [[nodiscard]] inline std::expected<void, std::error_code> createFile(const std::filesystem::path& path, std::string_view content,
                                                                         std::filesystem::perms permissions = kNewFilePermissions)
    {
        return createFile(path, std::as_bytes(std::span(content)), permissions);
    }

    /// Replaces the file `path` with the bytes `content` atomically: a reader, or the next start after a crash or a power loss,
    /// finds the old content or the new one, never a mix. On failure, the old file is untouched and nothing is left behind.
    /// An existing file keeps its permissions, not its owner; a symbolic link is replaced by the file, its target untouched.
    /// Costs two `fsync`, milliseconds on a disk: for the files that must survive (settings, saves), not for logs.
    [[nodiscard]] NVLIB_SYSTEM_API std::expected<void, std::error_code> writeFileAtomic(const std::filesystem::path& path,
                                                                                        std::span<const std::byte> content,
                                                                                        std::filesystem::perms permissions = kNewFilePermissions);

    /// Replaces the file `path` with the text `content` atomically, like writeFileAtomic() for bytes.
    [[nodiscard]] inline std::expected<void, std::error_code> writeFileAtomic(const std::filesystem::path& path, std::string_view content,
                                                                              std::filesystem::perms permissions = kNewFilePermissions)
    {
        return writeFileAtomic(path, std::as_bytes(std::span(content)), permissions);
    }

    /// @}
}
