/// @file
/// @brief The system calls of NVLib::FileSystem, behind one interface for every system: `Posix.cpp` implements it on
/// Linux, `Unsupported.cpp` elsewhere (`std::errc::function_not_supported`), and the CMake compiles one of them. The other
/// sources hold the logic, the same on every system. Private to the module, never installed.
#pragma once

#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/FileLock.hpp>

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <span>
#include <string_view>
#include <system_error>
#include <utility>

namespace NVLib::FileSystem::detail {

    /// An open file as the system gives it: a descriptor on POSIX, a `HANDLE` on Windows; both fit in this integer.
    using NativeHandle = std::intptr_t;

    /// No open file: -1 is both the invalid descriptor and `INVALID_HANDLE_VALUE`.
    inline constexpr NativeHandle kNoHandle = -1;

    /// How NativeFile::open() opens a file.
    enum class OpenMode : std::uint8_t {
        Read,           ///< To read.
        ReadNoFollow,   ///< To read; a symbolic link is refused (`too_many_symbolic_link_levels`), never followed.
        Truncate,       ///< To write; created when missing, emptied when it exists.
        Append,         ///< To write at its end; created when missing.
        CreateNew,      ///< To write; created, `file_exists` when it exists.
        Lock,           ///< To lock; created when missing. Read-only, so a lock file the user may only read works too.
    };

    /// What NativeFile::lock() does when another holder keeps the lock.
    enum class IfHeld : std::uint8_t { Wait, Fail };

    /// An open file, closed at the end of its scope, and never inherited by a child process. A call that a signal
    /// interrupts is retried.
    class NativeFile final {
    public:
        /// Opens the file `path`; a file it creates gets `permissions` minus the umask.
        [[nodiscard]] static std::expected<NativeFile, std::error_code> open(const std::filesystem::path& path, OpenMode mode,
                                                                            std::filesystem::perms permissions = kNewFilePermissions) noexcept;

        /// Takes the open file `handle`, as release() gave it.
        explicit NativeFile(NativeHandle handle) noexcept : _handle(handle) {}

        NativeFile(NativeFile&& other) noexcept : _handle(std::exchange(other._handle, kNoHandle)) {}
        NativeFile(const NativeFile&) = delete;
        NativeFile& operator=(NativeFile&&) = delete;
        NativeFile& operator=(const NativeFile&) = delete;

        /// Closes the file, without its error: call close() after a write.
        ~NativeFile() { static_cast<void>(close()); }

        /// Reads into `buffer`: the count of bytes read, 0 at the end of the file.
        [[nodiscard]] std::expected<std::size_t, std::error_code> read(std::span<std::byte> buffer) const noexcept;

        /// Writes all of `content`, through short writes.
        [[nodiscard]] std::error_code write(std::span<const std::byte> content) const noexcept;

        /// The size of the file in bytes, 0 when the system does not know it (`/proc`, a pipe); `is_a_directory` for a folder.
        [[nodiscard]] std::expected<std::uintmax_t, std::error_code> size() const noexcept;

        /// Maps the first `size` bytes of the file read-only into memory, `size` > 0; the mapping outlives the file, until unmap().
        [[nodiscard]] std::expected<void*, std::error_code> map(std::size_t size) const noexcept;

        /// Locks the file in `mode`; `operation_would_block` when another holder keeps it and `ifHeld` is `Fail`.
        [[nodiscard]] std::error_code lock(LockMode mode, IfHeld ifHeld) const noexcept;

        /// Releases the lock now, even when a child process still holds a copy of the file.
        void unlock() const noexcept;

        /// Gives the file `permissions`, flushes it to the disk, then closes it, even after an error: the file is ready to
        /// be renamed over its destination.
        [[nodiscard]] std::error_code commit(std::filesystem::perms permissions) noexcept;

        /// Closes the file. Its error matters after a write: a quota or a network file system may report a failed write
        /// only here.
        [[nodiscard]] std::error_code close() noexcept;

        /// Gives the open file up to the caller, who closes it: NativeFile(handle) takes it back.
        [[nodiscard]] NativeHandle release() noexcept { return std::exchange(_handle, kNoHandle); }

    private:
        NativeHandle _handle = kNoHandle;
    };

    /// A file created by createUniqueFile(), open to write.
    struct UniqueFile {
        NativeFile file;
        std::filesystem::path path;
    };

    /// Creates a new file in `folder`, named `prefix` + 6 random characters + `suffix`, private to the user (`0600`).
    [[nodiscard]] std::expected<UniqueFile, std::error_code> createUniqueFile(const std::filesystem::path& folder, std::string_view prefix,
                                                                              std::string_view suffix);

    /// Creates a new folder in `folder`, named `prefix` + 6 random characters, private to the user (`0700`).
    [[nodiscard]] std::expected<std::filesystem::path, std::error_code> createUniqueDirectory(const std::filesystem::path& folder,
                                                                                              std::string_view prefix);

    /// Creates the folder `path` in its existing parent, with `permissions` minus the umask; `file_exists` when it exists.
    [[nodiscard]] std::error_code makeDirectory(const std::filesystem::path& path, std::filesystem::perms permissions) noexcept;

    /// Unmaps what NativeFile::map() mapped; nothing for `nullptr`.
    void unmap(void* address, std::size_t size) noexcept;

    /// The permissions of the file that replaces `destination`: those of `destination` when it is a file, `permissions`
    /// minus the umask when it is missing or a symbolic link (replaced, not followed); `is_a_directory` for a folder.
    [[nodiscard]] std::expected<std::filesystem::perms, std::error_code> replacementPermissions(const std::filesystem::path& destination,
                                                                                               std::filesystem::perms permissions);

    /// Flushes the folder of `path` to the disk, so that a rename into it survives a power loss.
    [[nodiscard]] std::error_code syncFolderOf(const std::filesystem::path& path);
}
