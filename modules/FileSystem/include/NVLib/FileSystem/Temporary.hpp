/// @file
/// @brief FileSystem::TemporaryDirectory and FileSystem::TemporaryFile: a unique, private scratch directory or file, removed
/// at the end of its scope.
#pragma once

#include <NVLib/FileSystem/Export.hpp>
#include <NVLib/FileSystem/File.hpp>

#include <expected>
#include <filesystem>
#include <string_view>
#include <system_error>
#include <utility>

namespace NVLib::FileSystem {

    // NOLINTBEGIN(readability-redundant-member-init): without `{}`, GCC's -Wmissing-field-initializers warns the client
    // of every designated initializer that leaves the member out

    /// Where a TemporaryDirectory is created, and how it is named: `{.folder = "build", .prefix = "test-"}`.
    struct TemporaryDirectoryOptions {
        std::filesystem::path folder{};        ///< The folder it is created in; empty, the temporary folder of the system.
        std::string_view prefix = "nvlib-";    ///< The start of its name, before 6 random characters.
    };

    /// Where a TemporaryFile is created, and how it is named: `{.prefix = "report-", .suffix = ".json"}`.
    struct TemporaryFileOptions {
        std::filesystem::path folder{};        ///< The folder it is created in; empty, the temporary folder of the system.
        std::string_view prefix = "nvlib-";    ///< The start of its name, before 6 random characters.
        std::string_view suffix{};             ///< The end of its name, after the random characters.
    };

    // NOLINTEND(readability-redundant-member-init)

    /// A directory created atomically, private to the user (`0700`), and removed with its content at the end of its scope.
    /// Implemented on Linux; elsewhere, create() gives `std::errc::function_not_supported`.
    class TemporaryDirectory final {
    public:
        /// Creates the directory: `create()`, `create({.prefix = "build-"})`; `std::errc::invalid_argument` when the prefix
        /// holds a `/` or a `'\0'`, or the system's error.
        [[nodiscard]] NVLIB_FILESYSTEM_API static std::expected<TemporaryDirectory, std::error_code> create(const TemporaryDirectoryOptions& options = {});

        /// Takes the directory of `other`, which then owns nothing.
        TemporaryDirectory(TemporaryDirectory&& other) noexcept : _path(std::exchange(other._path, {})) {}

        /// Removes the directory it owns, then takes the one of `other`.
        NVLIB_FILESYSTEM_API TemporaryDirectory& operator=(TemporaryDirectory&& other) noexcept;

        TemporaryDirectory(const TemporaryDirectory&) = delete;
        TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

        /// Removes the directory and its content, without following symbolic links; an error is ignored.
        NVLIB_FILESYSTEM_API ~TemporaryDirectory();

        /// The absolute path of the directory; empty once moved from or released.
        [[nodiscard]] const std::filesystem::path& path() const noexcept { return _path; }

        /// Gives the path and keeps the directory on disk: removing it is then the caller's job.
        [[nodiscard]] std::filesystem::path release() noexcept { return std::exchange(_path, {}); }

    private:
        explicit TemporaryDirectory(std::filesystem::path path) noexcept : _path(std::move(path)) {}

        std::filesystem::path _path;
    };

    /// A file created empty, atomically and private to the user (`0600`), then closed: write it by its path. Removed at the
    /// end of its scope, unless persisted. Implemented on Linux; elsewhere, create() and persist() give
    /// `std::errc::function_not_supported`.
    class TemporaryFile final {
    public:
        /// Creates the file: `create()`, `create({.suffix = ".json"})`; `std::errc::invalid_argument` when the prefix or the
        /// suffix holds a `/` or a `'\0'`, or the system's error.
        [[nodiscard]] NVLIB_FILESYSTEM_API static std::expected<TemporaryFile, std::error_code> create(const TemporaryFileOptions& options = {});

        /// Takes the file of `other`, which then owns nothing.
        TemporaryFile(TemporaryFile&& other) noexcept : _path(std::exchange(other._path, {})) {}

        /// Removes the file it owns, then takes the one of `other`.
        NVLIB_FILESYSTEM_API TemporaryFile& operator=(TemporaryFile&& other) noexcept;

        TemporaryFile(const TemporaryFile&) = delete;
        TemporaryFile& operator=(const TemporaryFile&) = delete;

        /// Removes the file; an error is ignored.
        NVLIB_FILESYSTEM_API ~TemporaryFile();

        /// The absolute path of the file; empty once moved from, released or persisted.
        [[nodiscard]] const std::filesystem::path& path() const noexcept { return _path; }

        /// Gives the path and keeps the file on disk: removing it is then the caller's job.
        [[nodiscard]] std::filesystem::path release() noexcept { return std::exchange(_path, {}); }

        /// Replaces the file `destination` with this file atomically and durably, like writeFileAtomic(), for a file written
        /// by any means (a stream, another library); the object then owns nothing. On failure, it keeps the file for another
        /// try. Create the file in the folder of `destination`: a rename never crosses file systems (`cross_device_link`).
        [[nodiscard]] NVLIB_FILESYSTEM_API std::expected<void, std::error_code> persist(const std::filesystem::path& destination,
                                                                                        std::filesystem::perms permissions = kNewFilePermissions);

    private:
        explicit TemporaryFile(std::filesystem::path path) noexcept : _path(std::move(path)) {}

        std::filesystem::path _path;
    };
}
