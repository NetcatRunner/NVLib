#include "Platform.hpp"

#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/FileLock.hpp>
#include <NVLib/String/Parse.hpp>

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <fcntl.h>
#include <stdlib.h>   // NOLINT(modernize-deprecated-headers): mkdtemp() and mkostemps() are POSIX and GNU, in <stdlib.h> only
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

// The implementation of Platform.hpp on POSIX, compiled on Linux, the system it is tested on. Every descriptor is opened
// with O_CLOEXEC, so that a process started meanwhile by another thread never inherits it.

namespace NVLib::FileSystem::detail {

    namespace {

        /// The error of the system call that just failed, from `errno`.
        std::error_code lastError() noexcept
        {
            return {errno, std::generic_category()};
        }

        mode_t modeOf(std::filesystem::perms permissions) noexcept
        {
            return static_cast<mode_t>(permissions & std::filesystem::perms::mask);
        }

        int descriptorOf(NativeHandle handle) noexcept
        {
            return static_cast<int>(handle);
        }

        int flagsOf(OpenMode mode) noexcept
        {
            switch (mode) {
                case OpenMode::Read: return O_RDONLY;
                case OpenMode::ReadNoFollow: return O_RDONLY | O_NOFOLLOW;
                case OpenMode::Truncate: return O_WRONLY | O_CREAT | O_TRUNC;
                case OpenMode::Append: return O_WRONLY | O_CREAT | O_APPEND;
                case OpenMode::CreateNew: return O_WRONLY | O_CREAT | O_EXCL;
                case OpenMode::Lock: return O_RDONLY | O_CREAT;
            }
            std::unreachable();
        }

        /// open(), retried when a signal interrupts it; -1 and `errno` on failure.
        int openDescriptor(const std::filesystem::path& path, int flags, mode_t mode) noexcept
        {
            while (true) {
                const int descriptor = ::open(path.c_str(), flags | O_CLOEXEC, mode);   // NOLINT(cppcoreguidelines-pro-type-vararg): the POSIX API
                if (descriptor != -1 || errno != EINTR)
                    return descriptor;
            }
        }

        std::error_code closeDescriptor(int descriptor) noexcept
        {
            if (::close(descriptor) == -1 && errno != EINTR)   // after EINTR, Linux has closed it
                return lastError();
            return {};
        }

        /// The umask of the process, read in /proc: umask() reads it only by changing it, for every thread meanwhile.
        std::filesystem::perms currentUmask()
        {
            constexpr mode_t kUsualUmask = 022;
            constexpr int kOctal = 8;
            constexpr std::string_view kField = "\nUmask:";

            const std::expected<std::string, std::error_code> status = readFile("/proc/self/status");
            const std::size_t start = status ? status->find(kField) : std::string::npos;
            if (start == std::string::npos)
                return static_cast<std::filesystem::perms>(kUsualUmask);
            const std::string_view line = std::string_view(*status).substr(start + kField.size());
            return static_cast<std::filesystem::perms>(String::parseNumber<mode_t>(line.substr(0, line.find('\n')), kOctal).value_or(kUsualUmask));
        }

        /// `folder/prefixXXXXXXsuffix`: mkdtemp() and mkostemps() replace the `X` with a unique name.
        std::string nameTemplate(const std::filesystem::path& folder, std::string_view prefix, std::string_view suffix)
        {
            std::string name(prefix);
            name += "XXXXXX";
            name += suffix;
            return (folder / name).string();
        }

    }

    // ── NativeFile ───────────────────────────────────────────────────────────────────────────────

    std::expected<NativeFile, std::error_code> NativeFile::open(const std::filesystem::path& path, OpenMode mode,
                                                                std::filesystem::perms permissions) noexcept
    {
        const int descriptor = openDescriptor(path, flagsOf(mode), modeOf(permissions));
        if (descriptor == -1)
            return std::unexpected(lastError());
        return NativeFile(descriptor);
    }

    std::expected<std::size_t, std::error_code> NativeFile::read(std::span<std::byte> buffer) const noexcept
    {
        while (true) {
            const ssize_t count = ::read(descriptorOf(_handle), buffer.data(), buffer.size());
            if (count >= 0)
                return static_cast<std::size_t>(count);
            if (errno != EINTR)
                return std::unexpected(lastError());
        }
    }

    std::error_code NativeFile::write(std::span<const std::byte> content) const noexcept
    {
        while (!content.empty()) {
            const ssize_t count = ::write(descriptorOf(_handle), content.data(), content.size());
            if (count >= 0)
                content = content.subspan(static_cast<std::size_t>(count));
            else if (errno != EINTR)
                return lastError();
        }
        return {};
    }

    std::expected<std::uintmax_t, std::error_code> NativeFile::size() const noexcept
    {
        struct stat info{};
        if (::fstat(descriptorOf(_handle), &info) == -1)
            return std::unexpected(lastError());
        if (S_ISDIR(info.st_mode))
            return std::unexpected(std::make_error_code(std::errc::is_a_directory));
        return info.st_size > 0 ? static_cast<std::uintmax_t>(info.st_size) : 0;
    }

    std::expected<void*, std::error_code> NativeFile::map(std::size_t size) const noexcept
    {
        // NOLINTNEXTLINE(misc-const-correctness): read-only, but munmap() takes it back as void*
        void* const address = ::mmap(nullptr, size, PROT_READ, MAP_PRIVATE, descriptorOf(_handle), 0);
        if (address == MAP_FAILED)
            return std::unexpected(lastError());
        return address;
    }

    std::error_code NativeFile::lock(LockMode mode, IfHeld ifHeld) const noexcept
    {
        const int operation = (mode == LockMode::Shared ? LOCK_SH : LOCK_EX) | (ifHeld == IfHeld::Fail ? LOCK_NB : 0);
        while (::flock(descriptorOf(_handle), operation) == -1) {   // EINTR: a signal interrupted the wait, wait again
            if (errno != EINTR)
                return lastError();
        }
        return {};
    }

    void NativeFile::unlock() const noexcept
    {
        ::flock(descriptorOf(_handle), LOCK_UN);
    }

    std::error_code NativeFile::commit(std::filesystem::perms permissions) noexcept
    {
        const int descriptor = descriptorOf(_handle);
        const std::error_code error = ::fchmod(descriptor, modeOf(permissions)) == -1 || ::fsync(descriptor) == -1 ? lastError() : std::error_code();
        const std::error_code closeError = close();
        return error ? error : closeError;
    }

    std::error_code NativeFile::close() noexcept
    {
        const NativeHandle handle = std::exchange(_handle, kNoHandle);
        return handle == kNoHandle ? std::error_code() : closeDescriptor(descriptorOf(handle));
    }

    // ── Files and folders ────────────────────────────────────────────────────────────────────────

    std::expected<UniqueFile, std::error_code> createUniqueFile(const std::filesystem::path& folder, std::string_view prefix, std::string_view suffix)
    {
        if (!std::in_range<int>(suffix.size()))
            return std::unexpected(std::make_error_code(std::errc::filename_too_long));
        std::string name = nameTemplate(folder, prefix, suffix);
        const int descriptor = ::mkostemps(name.data(), static_cast<int>(suffix.size()), O_CLOEXEC);
        if (descriptor == -1)
            return std::unexpected(lastError());
        return UniqueFile{.file = NativeFile(descriptor), .path = std::move(name)};
    }

    std::expected<std::filesystem::path, std::error_code> createUniqueDirectory(const std::filesystem::path& folder, std::string_view prefix)
    {
        std::string name = nameTemplate(folder, prefix, "");
        if (::mkdtemp(name.data()) == nullptr)
            return std::unexpected(lastError());
        return std::filesystem::path(std::move(name));
    }

    std::error_code makeDirectory(const std::filesystem::path& path, std::filesystem::perms permissions) noexcept
    {
        return ::mkdir(path.c_str(), modeOf(permissions)) == 0 ? std::error_code() : lastError();
    }

    void unmap(void* address, std::size_t size) noexcept
    {
        if (address != nullptr)
            ::munmap(address, size);
    }

    std::expected<std::filesystem::perms, std::error_code> replacementPermissions(const std::filesystem::path& destination,
                                                                                  std::filesystem::perms permissions)
    {
        using std::filesystem::file_type;

        std::error_code error;
        const std::filesystem::file_status old = std::filesystem::symlink_status(destination, error);
        if (old.type() == file_type::directory)
            return std::unexpected(std::make_error_code(std::errc::is_a_directory));
        if (old.type() == file_type::regular)
            return old.permissions();
        if (error && old.type() != file_type::not_found)
            return std::unexpected(error);
        return permissions & ~currentUmask();
    }

    std::error_code syncFolderOf(const std::filesystem::path& path)
    {
        const int descriptor = openDescriptor(path.has_parent_path() ? path.parent_path() : ".", O_RDONLY | O_DIRECTORY, 0);
        if (descriptor == -1)
            return lastError();
        const std::error_code error = ::fsync(descriptor) == -1 ? lastError() : std::error_code();
        static_cast<void>(closeDescriptor(descriptor));
        return error;
    }
}
