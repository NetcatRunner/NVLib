#include <NVLib/FileSystem/FileLock.hpp>

#include "Platform/Platform.hpp"

#include <expected>
#include <filesystem>
#include <system_error>
#include <utility>

namespace NVLib::FileSystem {

    namespace {

        /// Opens the lock file `path`, created when missing, and locks it: the open file holds the lock.
        std::expected<detail::NativeHandle, std::error_code> acquire(const std::filesystem::path& path, LockMode mode, detail::IfHeld ifHeld)
        {
            std::expected<detail::NativeFile, std::error_code> file = detail::NativeFile::open(path, detail::OpenMode::Lock);
            if (!file)
                return std::unexpected(file.error());
            if (const std::error_code error = file->lock(mode, ifHeld))
                return std::unexpected(error);
            return file->release();
        }

        void unlockAndClose(detail::NativeHandle handle) noexcept
        {
            if (handle == detail::kNoHandle)
                return;
            const detail::NativeFile file(handle);
            file.unlock();
        }

    }

    std::expected<FileLock, std::error_code> FileLock::lock(const std::filesystem::path& path, LockMode mode)
    {
        const std::expected<detail::NativeHandle, std::error_code> handle = acquire(path, mode, detail::IfHeld::Wait);
        if (!handle)
            return std::unexpected(handle.error());
        return FileLock(*handle);
    }

    std::expected<FileLock, std::error_code> FileLock::tryLock(const std::filesystem::path& path, LockMode mode)
    {
        const std::expected<detail::NativeHandle, std::error_code> handle = acquire(path, mode, detail::IfHeld::Fail);
        if (!handle)
            return std::unexpected(handle.error());
        return FileLock(*handle);
    }

    FileLock& FileLock::operator=(FileLock&& other) noexcept
    {
        if (this != &other)
            unlockAndClose(std::exchange(_handle, std::exchange(other._handle, detail::kNoHandle)));
        return *this;
    }

    FileLock::~FileLock()
    {
        unlockAndClose(_handle);
    }
}
