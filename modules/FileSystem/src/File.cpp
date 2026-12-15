#include <NVLib/FileSystem/File.hpp>

#include "Platform/Platform.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <span>
#include <string>
#include <system_error>
#include <vector>

namespace NVLib::FileSystem {

    namespace {

        struct WriteTarget {
            detail::OpenMode mode;                // Truncate, Append or CreateNew
            std::filesystem::perms permissions;   // of a file it creates, minus the umask
        };

        /// Reads the file `path` to its end, in a `std::string` or a `std::vector<std::byte>`: one allocation when the system
        /// knows its size, a buffer that grows otherwise.
        template <typename Buffer>
        std::expected<Buffer, std::error_code> readAll(const std::filesystem::path& path, std::size_t maxSize)
        {
            constexpr std::size_t kChunk = 4096;

            const std::expected<detail::NativeFile, std::error_code> file = detail::NativeFile::open(path, detail::OpenMode::Read);
            if (!file)
                return std::unexpected(file.error());
            const std::expected<std::uintmax_t, std::error_code> sizeHint = file->size();   // 0 when unknown: /proc, a device, a pipe
            if (!sizeHint)
                return std::unexpected(sizeHint.error());

            Buffer content;
            const std::size_t limit = std::min(maxSize, content.max_size() - 1);   // the buffer holds one byte more, to see that it is exceeded
            if (*sizeHint > limit)
                return std::unexpected(std::make_error_code(std::errc::file_too_large));
            // The size, plus one byte for the read that finds the end: one allocation. Unknown, the buffer grows.
            content.resize(*sizeHint > 0 ? static_cast<std::size_t>(*sizeHint) + 1 : std::min(kChunk, limit + 1));

            std::size_t size = 0;
            while (true) {
                if (size == content.size()) {   // full: the size is unknown, or the file grew
                    if (size > limit)
                        return std::unexpected(std::make_error_code(std::errc::file_too_large));
                    content.resize(std::min(size * 2, limit + 1));
                }
                const std::expected<std::size_t, std::error_code> count = file->read(std::as_writable_bytes(std::span(content).subspan(size)));
                if (!count)
                    return std::unexpected(count.error());
                if (*count == 0)
                    break;
                size += *count;
            }
            content.resize(size);
            return content;   // the file closes here: after a read, an error of close() loses nothing
        }

        std::expected<void, std::error_code> writeTo(const std::filesystem::path& path, std::span<const std::byte> content, WriteTarget target)
        {
            std::expected<detail::NativeFile, std::error_code> file = detail::NativeFile::open(path, target.mode, target.permissions);
            if (!file)
                return std::unexpected(file.error());
            std::error_code error = file->write(content);
            const std::error_code closeError = file->close();
            if (!error)
                error = closeError;
            if (!error)
                return {};
            if (target.mode == detail::OpenMode::CreateNew) {   // created by this call: never leave it half written
                std::error_code ignored;
                std::filesystem::remove(path, ignored);
            }
            return std::unexpected(error);
        }

        // A temporary in the same folder (a rename is atomic only within one file system), flushed to the disk, renamed over
        // `path`, then the folder flushed, so that the rename itself survives a power loss.
        std::expected<void, std::error_code> replaceAtomically(const std::filesystem::path& path, std::span<const std::byte> content,
                                                               std::filesystem::perms permissions)
        {
            const std::expected<std::filesystem::perms, std::error_code> replacement = detail::replacementPermissions(path, permissions);
            if (!replacement)
                return std::unexpected(replacement.error());

            const std::filesystem::path folder = path.has_parent_path() ? path.parent_path() : ".";
            std::expected<detail::UniqueFile, std::error_code> temporary = detail::createUniqueFile(folder, "." + path.filename().string() + ".", "");
            if (!temporary)
                return std::unexpected(temporary.error());

            std::error_code error = temporary->file.write(content);
            const std::error_code commitError = temporary->file.commit(*replacement);   // closed, even after an error
            if (!error)
                error = commitError;
            if (!error)
                std::filesystem::rename(temporary->path, path, error);
            if (error) {
                std::error_code ignored;
                std::filesystem::remove(temporary->path, ignored);
                return std::unexpected(error);
            }
            if (const std::error_code folderError = detail::syncFolderOf(path))
                return std::unexpected(folderError);
            return {};
        }

    }

    // ── Reading ─────────────────────────────────────────────────────────────────────────────────

    std::expected<std::string, std::error_code> readFile(const std::filesystem::path& path, std::size_t maxSize)
    {
        return readAll<std::string>(path, maxSize);
    }

    std::expected<std::vector<std::byte>, std::error_code> readFileBytes(const std::filesystem::path& path, std::size_t maxSize)
    {
        return readAll<std::vector<std::byte>>(path, maxSize);
    }

    // ── Writing ─────────────────────────────────────────────────────────────────────────────────

    std::expected<void, std::error_code> writeFile(const std::filesystem::path& path, std::span<const std::byte> content, std::filesystem::perms permissions)
    {
        return writeTo(path, content, {.mode = detail::OpenMode::Truncate, .permissions = permissions});
    }

    std::expected<void, std::error_code> appendFile(const std::filesystem::path& path, std::span<const std::byte> content, std::filesystem::perms permissions)
    {
        return writeTo(path, content, {.mode = detail::OpenMode::Append, .permissions = permissions});
    }

    std::expected<void, std::error_code> createFile(const std::filesystem::path& path, std::span<const std::byte> content, std::filesystem::perms permissions)
    {
        return writeTo(path, content, {.mode = detail::OpenMode::CreateNew, .permissions = permissions});
    }

    std::expected<void, std::error_code> writeFileAtomic(const std::filesystem::path& path, std::span<const std::byte> content,
                                                         std::filesystem::perms permissions)
    {
        return replaceAtomically(path, content, permissions);
    }
}
