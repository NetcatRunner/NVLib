#include <NVLib/System/File.hpp>
#include <NVLib/String/Parse.hpp>

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#if defined(__linux__)
#include <fcntl.h>
#include <stdlib.h>   // NOLINT(modernize-deprecated-headers): mkostemp() is GNU, in <stdlib.h> only
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

// Every function opens its file once and closes it once, with no return in between: the work on the open file is done by
// helpers that never close it.

namespace NVLib::System {

    namespace {

        /// What a write does to a file that exists already.
        enum class IfExists : std::uint8_t { Truncate, Append, Fail };

        struct WriteTarget {
            IfExists ifExists;
            std::filesystem::perms permissions;   // of a file it creates, minus the umask
        };

#if defined(__linux__)

        std::error_code lastError() noexcept
        {
            return {errno, std::generic_category()};
        }

        mode_t modeOf(std::filesystem::perms permissions) noexcept
        {
            return static_cast<mode_t>(permissions & std::filesystem::perms::mask);
        }

        /// open(), retried when a signal interrupts it, and never inherited by a child process; -1 and `errno` on failure.
        int openFile(const std::filesystem::path& path, int flags, mode_t mode = 0) noexcept
        {
            while (true) {
                const int descriptor = ::open(path.c_str(), flags | O_CLOEXEC, mode);   // NOLINT(cppcoreguidelines-pro-type-vararg): the POSIX API
                if (descriptor != -1 || errno != EINTR)
                    return descriptor;
            }
        }

        /// close(), whose error matters after a write: a quota or a network file system may report a failed write only there.
        std::error_code closeFile(int descriptor) noexcept
        {
            if (::close(descriptor) == -1 && errno != EINTR)   // after EINTR, Linux has closed it
                return lastError();
            return {};
        }

        /// Reads the open `descriptor` to its end, in a `std::string` or a `std::vector<std::byte>`; `sizeHint` is the size of
        /// the file, 0 when unknown.
        template <typename Buffer>
        std::expected<Buffer, std::error_code> readOpenFile(int descriptor, std::uintmax_t sizeHint, std::size_t maxSize)
        {
            constexpr std::size_t kChunk = 4096;

            Buffer content;
            const std::size_t limit = std::min(maxSize, content.max_size() - 1);   // the buffer holds one byte more, to see that it is exceeded
            if (sizeHint > limit)
                return std::unexpected(std::make_error_code(std::errc::file_too_large));
            // The size, plus one byte for the read that finds the end: one allocation. Unknown, the buffer grows.
            content.resize(sizeHint > 0 ? static_cast<std::size_t>(sizeHint) + 1 : std::min(kChunk, limit + 1));

            std::size_t size = 0;
            while (true) {
                if (size == content.size()) {   // full: the size is unknown, or the file grew
                    if (size > limit)
                        return std::unexpected(std::make_error_code(std::errc::file_too_large));
                    content.resize(std::min(size * 2, limit + 1));
                }
                const auto free = std::span(content).subspan(size);
                const ssize_t count = ::read(descriptor, free.data(), free.size());
                if (count == 0)
                    break;
                if (count > 0)
                    size += static_cast<std::size_t>(count);
                else if (errno != EINTR)
                    return std::unexpected(lastError());
            }
            content.resize(size);
            return content;
        }

        /// Writes all of `content`, through short writes and signals.
        std::error_code writeOpenFile(int descriptor, std::span<const std::byte> content) noexcept
        {
            while (!content.empty()) {
                const ssize_t count = ::write(descriptor, content.data(), content.size());
                if (count >= 0)
                    content = content.subspan(static_cast<std::size_t>(count));
                else if (errno != EINTR)
                    return lastError();
            }
            return {};
        }

        template <typename Buffer>
        std::expected<Buffer, std::error_code> readAll(const std::filesystem::path& path, std::size_t maxSize)
        {
            std::error_code sizeError;
            const std::uintmax_t size = std::filesystem::file_size(path, sizeError);   // unknown for /proc (0), a device, a pipe
            const int descriptor = openFile(path, O_RDONLY);
            if (descriptor == -1)
                return std::unexpected(lastError());
            std::expected<Buffer, std::error_code> content = readOpenFile<Buffer>(descriptor, sizeError ? 0 : size, maxSize);
            static_cast<void>(closeFile(descriptor));   // after a read, an error of close() loses nothing
            return content;
        }

        std::expected<void, std::error_code> writeTo(const std::filesystem::path& path, std::span<const std::byte> content, WriteTarget target)
        {
            int flags = O_WRONLY | O_CREAT;
            switch (target.ifExists) {
                case IfExists::Truncate: flags |= O_TRUNC; break;
                case IfExists::Append: flags |= O_APPEND; break;
                case IfExists::Fail: flags |= O_EXCL; break;
            }
            const int descriptor = openFile(path, flags, modeOf(target.permissions));
            if (descriptor == -1)
                return std::unexpected(lastError());
            const std::error_code writeError = writeOpenFile(descriptor, content);
            const std::error_code closeError = closeFile(descriptor);
            if (writeError || closeError)
                return std::unexpected(writeError ? writeError : closeError);
            return {};
        }

        /// The umask of the process, read in /proc: umask() reads it only by changing it, for every thread meanwhile.
        mode_t currentUmask()
        {
            constexpr mode_t kUsualUmask = 022;
            constexpr int kOctal = 8;
            constexpr std::string_view kField = "\nUmask:";

            const std::expected<std::string, std::error_code> status = readFile("/proc/self/status");
            const std::size_t start = status ? status->find(kField) : std::string::npos;
            if (start == std::string::npos)
                return kUsualUmask;
            const std::string_view line = std::string_view(*status).substr(start + kField.size());
            return String::parseNumber<mode_t>(line.substr(0, line.find('\n')), kOctal).value_or(kUsualUmask);
        }

        /// The permissions of the file that replaces `path`: those of `path` when it is a file, `permissions` minus the umask
        /// when it is missing or a symbolic link (replaced, not followed).
        std::expected<mode_t, std::error_code> replacementMode(const std::filesystem::path& path, std::filesystem::perms permissions)
        {
            using std::filesystem::file_type;

            std::error_code error;
            const std::filesystem::file_status old = std::filesystem::symlink_status(path, error);
            if (old.type() == file_type::directory)
                return std::unexpected(std::make_error_code(std::errc::is_a_directory));
            if (old.type() == file_type::regular)
                return modeOf(old.permissions());
            if (error && old.type() != file_type::not_found)
                return std::unexpected(error);
            return modeOf(permissions) & ~currentUmask();
        }

        /// Writes `content` into the open temporary, gives it `mode`, and flushes it to the disk.
        std::error_code writeDurably(int descriptor, std::span<const std::byte> content, mode_t mode) noexcept
        {
            if (const std::error_code error = writeOpenFile(descriptor, content))
                return error;
            if (::fchmod(descriptor, mode) == -1 || ::fsync(descriptor) == -1)
                return lastError();
            return {};
        }

        /// Flushes `folder` to the disk, so that a rename in it survives a power loss.
        std::error_code syncFolder(const std::filesystem::path& folder)
        {
            const int descriptor = openFile(folder, O_RDONLY | O_DIRECTORY);
            if (descriptor == -1)
                return lastError();
            const std::error_code error = ::fsync(descriptor) == -1 ? lastError() : std::error_code();
            static_cast<void>(closeFile(descriptor));
            return error;
        }

        // A temporary in the same folder (a rename is atomic only within one file system), flushed to the disk, renamed over
        // `path`, then the folder flushed, so that the rename itself survives a power loss.
        std::expected<void, std::error_code> replaceAtomically(const std::filesystem::path& path, std::span<const std::byte> content,
                                                               std::filesystem::perms permissions)
        {
            const std::expected<mode_t, std::error_code> mode = replacementMode(path, permissions);
            if (!mode)
                return std::unexpected(mode.error());

            const std::filesystem::path folder = path.has_parent_path() ? path.parent_path() : ".";
            std::string temporary = (folder / ("." + path.filename().string() + ".XXXXXX")).string();
            const int descriptor = ::mkostemp(temporary.data(), O_CLOEXEC);
            if (descriptor == -1)
                return std::unexpected(lastError());

            std::error_code error = writeDurably(descriptor, content, *mode);
            const std::error_code closeError = closeFile(descriptor);
            if (!error)
                error = closeError;
            if (!error)
                std::filesystem::rename(temporary, path, error);
            if (error) {
                std::error_code ignored;
                std::filesystem::remove(temporary, ignored);
                return std::unexpected(error);
            }

            if (const std::error_code folderError = syncFolder(folder))
                return std::unexpected(folderError);
            return {};
        }

#else

        template <typename Buffer>
        std::expected<Buffer, std::error_code> readAll(const std::filesystem::path& /*path*/, std::size_t /*maxSize*/)
        {
            return std::unexpected(std::make_error_code(std::errc::function_not_supported));
        }

        std::expected<void, std::error_code> writeTo(const std::filesystem::path& /*path*/, std::span<const std::byte> /*content*/, WriteTarget /*target*/)
        {
            return std::unexpected(std::make_error_code(std::errc::function_not_supported));
        }

        std::expected<void, std::error_code> replaceAtomically(const std::filesystem::path& /*path*/, std::span<const std::byte> /*content*/,
                                                               std::filesystem::perms /*permissions*/)
        {
            return std::unexpected(std::make_error_code(std::errc::function_not_supported));
        }

#endif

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
        return writeTo(path, content, {.ifExists = IfExists::Truncate, .permissions = permissions});
    }

    std::expected<void, std::error_code> appendFile(const std::filesystem::path& path, std::span<const std::byte> content, std::filesystem::perms permissions)
    {
        return writeTo(path, content, {.ifExists = IfExists::Append, .permissions = permissions});
    }

    std::expected<void, std::error_code> createFile(const std::filesystem::path& path, std::span<const std::byte> content, std::filesystem::perms permissions)
    {
        return writeTo(path, content, {.ifExists = IfExists::Fail, .permissions = permissions});
    }

    std::expected<void, std::error_code> writeFileAtomic(const std::filesystem::path& path, std::span<const std::byte> content,
                                                         std::filesystem::perms permissions)
    {
        return replaceAtomically(path, content, permissions);
    }
}
