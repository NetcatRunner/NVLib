#include <NVLib/System/Paths.hpp>

#include "Platform/Paths.hpp"

#include <expected>
#include <filesystem>
#include <system_error>

namespace NVLib::System {

    std::expected<std::filesystem::path, std::error_code> executablePath()
    {
        const std::expected<std::filesystem::path, std::error_code> file = detail::executableFile();
        if (!file)
            return std::unexpected(file.error());

        // Resolves the links, and fails when the file is gone: never a path that does not exist.
        std::error_code error;
        std::filesystem::path path = std::filesystem::canonical(*file, error);
        if (error)
            return std::unexpected(error);
        return path;
    }

    std::expected<std::filesystem::path, std::error_code> executableDirectory()
    {
        return executablePath().transform([](const std::filesystem::path& path) { return path.parent_path(); });
    }
}
