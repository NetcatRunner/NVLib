/// @file
/// @brief FileSystem::FileLock: a lock shared by processes through a file, released at the end of its scope.
#pragma once

#include <NVLib/FileSystem/Export.hpp>

#include <cstdint>
#include <expected>
#include <filesystem>
#include <system_error>
#include <utility>

namespace NVLib::FileSystem {

    /// How a FileLock is held.
    enum class LockMode : std::uint8_t {
        Exclusive,   ///< One holder: the writer.
        Shared,      ///< Many holders, and no exclusive one: the readers.
    };

    /// A lock shared by processes through a file (`flock`): one instance of an application, one writer of a shared cache.
    /// Released at the end of its scope, or when the process ends, even by a crash. Advisory: it binds only the code that
    /// takes it. The file is created when missing and never removed. Implemented on Linux; elsewhere, lock() and tryLock()
    /// give `std::errc::function_not_supported`.
    /// @warning Not recursive: a thread that calls lock() on a file it already locks waits forever.
    class FileLock final {
    public:
        /// Waits until the lock on the file `path` is free, then takes it: `FileLock::lock(folder / "cache.lock")`.
        [[nodiscard]] NVLIB_FILESYSTEM_API static std::expected<FileLock, std::error_code> lock(const std::filesystem::path& path,
                                                                                                LockMode mode = LockMode::Exclusive);

        /// Takes the lock on the file `path` if it is free, without waiting: `std::errc::operation_would_block` otherwise.
        [[nodiscard]] NVLIB_FILESYSTEM_API static std::expected<FileLock, std::error_code> tryLock(const std::filesystem::path& path,
                                                                                                   LockMode mode = LockMode::Exclusive);

        /// Takes the lock of `other`, which then holds nothing.
        FileLock(FileLock&& other) noexcept : _handle(std::exchange(other._handle, -1)) {}

        /// Releases the lock it holds, then takes the one of `other`.
        NVLIB_FILESYSTEM_API FileLock& operator=(FileLock&& other) noexcept;

        FileLock(const FileLock&) = delete;
        FileLock& operator=(const FileLock&) = delete;

        /// Releases the lock.
        NVLIB_FILESYSTEM_API ~FileLock();

    private:
        explicit FileLock(std::intptr_t handle) noexcept : _handle(handle) {}

        std::intptr_t _handle = -1;   // the open lock file, as the system gives it (a descriptor, a HANDLE); -1 when it holds nothing
    };
}
