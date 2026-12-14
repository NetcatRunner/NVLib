/// @file
/// @brief System::TemporaryDirectory and System::TemporaryFile: a unique, private scratch directory or file, removed at the end of its scope.
#pragma once

#include <NVLib/System/Export.hpp>

#include <expected>
#include <filesystem>
#include <string_view>
#include <system_error>
#include <utility>

namespace NVLib::System {

    /// A directory created in `std::filesystem::temp_directory_path()`, removed with its content when the object is destroyed.
    /// Named `prefix` and random characters, created atomically and private to the user (permissions `0700`).
    /// Implemented on Linux; elsewhere, create() gives `std::errc::function_not_supported`.
    class TemporaryDirectory final {
    public:
        /// Creates the directory; `std::errc::invalid_argument` when `prefix` holds a `/` or a `'\0'`, or the system's error.
        [[nodiscard]] NVLIB_SYSTEM_API static std::expected<TemporaryDirectory, std::error_code> create(std::string_view prefix = "nvlib-");

        /// Takes the directory of `other`, which then owns nothing.
        TemporaryDirectory(TemporaryDirectory&& other) noexcept : _path(std::exchange(other._path, {})) {}

        /// Removes the directory it owns, then takes the one of `other`.
        NVLIB_SYSTEM_API TemporaryDirectory& operator=(TemporaryDirectory&& other) noexcept;

        TemporaryDirectory(const TemporaryDirectory&) = delete;
        TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

        /// Removes the directory and its content, without following symbolic links; an error is ignored.
        NVLIB_SYSTEM_API ~TemporaryDirectory();

        /// The path of the directory; empty once moved from or released.
        [[nodiscard]] const std::filesystem::path& path() const noexcept { return _path; }

        /// Gives the path and keeps the directory on disk: removing it is then the caller's job.
        [[nodiscard]] std::filesystem::path release() noexcept { return std::exchange(_path, {}); }

    private:
        explicit TemporaryDirectory(std::filesystem::path path) noexcept : _path(std::move(path)) {}

        std::filesystem::path _path;
    };

    /// A file created empty in `std::filesystem::temp_directory_path()`, removed when the object is destroyed.
    /// Named `prefix`, random characters and `suffix`, created atomically and private to the user (permissions `0600`),
    /// then closed: open it by its path. Implemented on Linux; elsewhere, create() gives `std::errc::function_not_supported`.
    class TemporaryFile final {
    public:
        /// Creates the file, with `suffix` at the end of its name: `create("report-", ".json")`;
        /// `std::errc::invalid_argument` when `prefix` or `suffix` holds a `/` or a `'\0'`, or the system's error.
        [[nodiscard]] NVLIB_SYSTEM_API static std::expected<TemporaryFile, std::error_code> create(std::string_view prefix = "nvlib-",
                                                                                                   std::string_view suffix = "");

        /// Takes the file of `other`, which then owns nothing.
        TemporaryFile(TemporaryFile&& other) noexcept : _path(std::exchange(other._path, {})) {}

        /// Removes the file it owns, then takes the one of `other`.
        NVLIB_SYSTEM_API TemporaryFile& operator=(TemporaryFile&& other) noexcept;

        TemporaryFile(const TemporaryFile&) = delete;
        TemporaryFile& operator=(const TemporaryFile&) = delete;

        /// Removes the file; an error is ignored.
        NVLIB_SYSTEM_API ~TemporaryFile();

        /// The path of the file; empty once moved from or released.
        [[nodiscard]] const std::filesystem::path& path() const noexcept { return _path; }

        /// Gives the path and keeps the file on disk: removing it is then the caller's job.
        [[nodiscard]] std::filesystem::path release() noexcept { return std::exchange(_path, {}); }

    private:
        explicit TemporaryFile(std::filesystem::path path) noexcept : _path(std::move(path)) {}

        std::filesystem::path _path;
    };
}
