#include "Platform.hpp"

#include <NVLib/FileSystem/FileLock.hpp>

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <span>
#include <string_view>
#include <system_error>

// The implementation of Platform.hpp on a system NVLib does not support yet: what needs the system gives
// std::errc::function_not_supported. No file is ever opened, so the members of NativeFile are never called on an open one.

// NOLINTBEGIN(readability-convert-member-functions-to-static): the members of NativeFile, which use the handle elsewhere
namespace NVLib::FileSystem::detail {

    namespace {

        std::error_code unsupported() noexcept
        {
            return std::make_error_code(std::errc::function_not_supported);
        }

    }

    // ── NativeFile ───────────────────────────────────────────────────────────────────────────────

    std::expected<NativeFile, std::error_code> NativeFile::open(const std::filesystem::path& /*path*/, OpenMode /*mode*/,
                                                                std::filesystem::perms /*permissions*/) noexcept
    {
        return std::unexpected(unsupported());
    }

    std::expected<std::size_t, std::error_code> NativeFile::read(std::span<std::byte> /*buffer*/) const noexcept
    {
        return std::unexpected(unsupported());
    }

    std::error_code NativeFile::write(std::span<const std::byte> /*content*/) const noexcept
    {
        return unsupported();
    }

    std::expected<std::uintmax_t, std::error_code> NativeFile::size() const noexcept
    {
        return std::unexpected(unsupported());
    }

    std::expected<void*, std::error_code> NativeFile::map(std::size_t /*size*/) const noexcept
    {
        return std::unexpected(unsupported());
    }

    std::error_code NativeFile::lock(LockMode /*mode*/, IfHeld /*ifHeld*/) const noexcept
    {
        return unsupported();
    }

    void NativeFile::unlock() const noexcept {}

    std::error_code NativeFile::commit(std::filesystem::perms /*permissions*/) noexcept
    {
        return close();
    }

    std::error_code NativeFile::close() noexcept
    {
        _handle = kNoHandle;
        return {};
    }

    // ── Files and folders ────────────────────────────────────────────────────────────────────────

    std::expected<UniqueFile, std::error_code> createUniqueFile(const std::filesystem::path& /*folder*/, std::string_view /*prefix*/,
                                                                std::string_view /*suffix*/)
    {
        return std::unexpected(unsupported());
    }

    std::expected<std::filesystem::path, std::error_code> createUniqueDirectory(const std::filesystem::path& /*folder*/, std::string_view /*prefix*/)
    {
        return std::unexpected(unsupported());
    }

    std::error_code makeDirectory(const std::filesystem::path& /*path*/, std::filesystem::perms /*permissions*/) noexcept
    {
        return unsupported();
    }

    void unmap(void* /*address*/, std::size_t /*size*/) noexcept {}

    std::expected<std::filesystem::perms, std::error_code> replacementPermissions(const std::filesystem::path& /*destination*/,
                                                                                  std::filesystem::perms /*permissions*/)
    {
        return std::unexpected(unsupported());
    }

    std::error_code syncFolderOf(const std::filesystem::path& /*path*/)
    {
        return unsupported();
    }
}
// NOLINTEND(readability-convert-member-functions-to-static)
