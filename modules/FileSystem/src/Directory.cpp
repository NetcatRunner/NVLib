#include <NVLib/FileSystem/Directory.hpp>

#include "Platform/Platform.hpp"

#include <cstdint>
#include <expected>
#include <filesystem>
#include <system_error>
#include <utility>
#include <vector>

namespace NVLib::FileSystem {

    namespace {

        /// Whether `error` says that the entry is gone: removed between its listing and its use.
        bool isGone(const std::error_code& error) noexcept
        {
            return error == std::errc::no_such_file_or_directory;
        }

        /// Adds the sizes of the regular files right inside `folder` to `total`, and its sub-folders to `pending`.
        std::error_code measure(const std::filesystem::path& folder, std::uintmax_t& total, std::vector<std::filesystem::path>& pending)
        {
            std::error_code error;
            for (std::filesystem::directory_iterator entry(folder, error), end; !error && entry != end; entry.increment(error)) {
                const std::filesystem::file_type type = entry->symlink_status(error).type();   // a link is never followed
                if (type == std::filesystem::file_type::directory)
                    pending.push_back(entry->path());
                else if (type == std::filesystem::file_type::regular) {
                    const std::uintmax_t size = entry->file_size(error);
                    if (!error)
                        total += size;
                }
                if (isGone(error))
                    error.clear();
            }
            return error;
        }

    }

    std::expected<void, std::error_code> createDirectories(const std::filesystem::path& path, std::filesystem::perms permissions)
    {
        if (path.empty())
            return std::unexpected(std::make_error_code(std::errc::no_such_file_or_directory));
        std::error_code error;
        if (std::filesystem::is_directory(path, error))
            return {};

        // Each folder from the root, so that every missing one is created with its permissions.
        std::filesystem::path folder;
        for (const std::filesystem::path& part : path) {
            folder /= part;
            if (part.empty())   // after a final separator
                continue;
            const std::error_code made = detail::makeDirectory(folder, permissions);
            if (!made)
                continue;
            if (made != std::errc::file_exists)
                return std::unexpected(made);
            if (!std::filesystem::is_directory(folder, error))   // a link to a folder is a folder
                return std::unexpected(error ? error : std::make_error_code(std::errc::not_a_directory));
        }
        return {};
    }

    std::expected<std::uintmax_t, std::error_code> directorySize(const std::filesystem::path& folder)
    {
        std::uintmax_t total = 0;
        std::vector<std::filesystem::path> pending;
        if (const std::error_code error = measure(folder, total, pending))
            return std::unexpected(error);
        while (!pending.empty()) {
            const std::filesystem::path next = std::move(pending.back());
            pending.pop_back();
            if (const std::error_code error = measure(next, total, pending); error && !isGone(error))
                return std::unexpected(error);
        }
        return total;
    }

    std::expected<std::uintmax_t, std::error_code> clearDirectory(const std::filesystem::path& folder)
    {
        std::uintmax_t removed = 0;
        std::error_code error;
        for (std::filesystem::directory_iterator entry(folder, error), end; !error && entry != end; entry.increment(error)) {
            const std::uintmax_t count = std::filesystem::remove_all(entry->path(), error);
            if (!error)
                removed += count;
        }
        if (error)
            return std::unexpected(error);
        return removed;
    }
}
