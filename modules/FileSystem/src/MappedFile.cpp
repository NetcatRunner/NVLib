#include <NVLib/FileSystem/MappedFile.hpp>

#include "Platform/Platform.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <system_error>
#include <utility>

namespace NVLib::FileSystem {

    std::expected<MappedFile, std::error_code> MappedFile::open(const std::filesystem::path& path)
    {
        const std::expected<detail::NativeFile, std::error_code> file = detail::NativeFile::open(path, detail::OpenMode::Read);
        if (!file)
            return std::unexpected(file.error());
        const std::expected<std::uintmax_t, std::error_code> size = file->size();
        if (!size)
            return std::unexpected(size.error());
        if (*size == 0)   // empty, or a size the system does not report (/proc): nothing to map, a mapping holds one byte at least
            return MappedFile(nullptr, 0);
        if (!std::in_range<std::size_t>(*size))   // beyond the address space of a 32-bit build
            return std::unexpected(std::make_error_code(std::errc::file_too_large));

        const std::expected<void*, std::error_code> address = file->map(static_cast<std::size_t>(*size));
        if (!address)
            return std::unexpected(address.error());
        return MappedFile(*address, static_cast<std::size_t>(*size));   // the mapping stays valid once the file is closed
    }

    MappedFile& MappedFile::operator=(MappedFile&& other) noexcept
    {
        if (this != &other) {
            detail::unmap(_address, _size);
            _address = std::exchange(other._address, nullptr);
            _size = std::exchange(other._size, 0);
        }
        return *this;
    }

    MappedFile::~MappedFile()
    {
        detail::unmap(_address, _size);
    }
}
