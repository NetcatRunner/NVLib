#include <NVLib/System/Paths.hpp>

#include "Platform/Paths.hpp"

#include <expected>
#include <filesystem>
#include <optional>
#include <system_error>

namespace NVLib::System {

    // ── The running executable ───────────────────────────────────────────────────────────────────

    std::expected<std::filesystem::path, std::error_code> executablePath()
    {
        const std::expected<std::filesystem::path, std::error_code> file = detail::executableFile();
        if (!file)
            return std::unexpected(file.error());

        // canonical() fails when the file is gone: never a path that does not exist.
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

    // ── The folders of the user ──────────────────────────────────────────────────────────────────

    std::optional<std::filesystem::path> homeDirectory()
    {
        return detail::userDirectory(detail::UserDirectory::Home);
    }

    std::optional<std::filesystem::path> configDirectory()
    {
        return detail::userDirectory(detail::UserDirectory::Config);
    }

    std::optional<std::filesystem::path> cacheDirectory()
    {
        return detail::userDirectory(detail::UserDirectory::Cache);
    }

    std::optional<std::filesystem::path> dataDirectory()
    {
        return detail::userDirectory(detail::UserDirectory::Data);
    }

    std::optional<std::filesystem::path> stateDirectory()
    {
        return detail::userDirectory(detail::UserDirectory::State);
    }
}
