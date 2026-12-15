/// @file
/// @brief FileSystem::MappedFile: the bytes of a file read in place, mapped into memory without being copied.
#pragma once

#include <NVLib/FileSystem/Export.hpp>

#include <cstddef>
#include <expected>
#include <filesystem>
#include <span>
#include <string_view>
#include <system_error>
#include <utility>

namespace NVLib::FileSystem {

    /// A file mapped read-only into memory: its bytes are viewed in place, without a copy, loaded page by page by the system
    /// as they are read. To parse a large file with views: `String::split(mapped->text(), "\n")` copies nothing.
    /// An empty file maps nothing and is valid; a file whose size the system does not report (`/proc`) maps as empty too:
    /// read it with readFile(). Implemented on Linux; elsewhere, open() gives `std::errc::function_not_supported`.
    /// @warning The views of bytes() and text() live as long as the `MappedFile`.
    /// @warning If another process truncates the file meanwhile, reading past its new end raises `SIGBUS`: map files that
    /// do not change while they are read.
    class MappedFile final {
    public:
        /// Maps the file `path`; `no_such_file_or_directory`, `is_a_directory`, `permission_denied`, or the system's error.
        [[nodiscard]] NVLIB_FILESYSTEM_API static std::expected<MappedFile, std::error_code> open(const std::filesystem::path& path);

        /// Takes the mapping of `other`, which is then empty; the views already taken stay valid.
        MappedFile(MappedFile&& other) noexcept : _address(std::exchange(other._address, nullptr)), _size(std::exchange(other._size, 0)) {}

        /// Unmaps the file it maps, then takes the mapping of `other`.
        NVLIB_FILESYSTEM_API MappedFile& operator=(MappedFile&& other) noexcept;

        MappedFile(const MappedFile&) = delete;
        MappedFile& operator=(const MappedFile&) = delete;

        /// Unmaps the file.
        NVLIB_FILESYSTEM_API ~MappedFile();

        /// The bytes of the file.
        [[nodiscard]] std::span<const std::byte> bytes() const noexcept { return {static_cast<const std::byte*>(_address), _size}; }

        /// The bytes of the file as text, whatever its encoding.
        [[nodiscard]] std::string_view text() const noexcept { return {static_cast<const char*>(_address), _size}; }

        /// The size of the file, in bytes.
        [[nodiscard]] std::size_t size() const noexcept { return _size; }

        /// Whether the file is empty, or moved from.
        [[nodiscard]] bool empty() const noexcept { return _size == 0; }

    private:
        MappedFile(void* address, std::size_t size) noexcept : _address(address), _size(size) {}

        void* _address = nullptr;   // what mmap() gives and munmap() takes back; nullptr when nothing is mapped
        std::size_t _size = 0;
    };
}
