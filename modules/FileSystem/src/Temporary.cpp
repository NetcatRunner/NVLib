#include <NVLib/FileSystem/Temporary.hpp>

#include "Platform/Platform.hpp"

#include <expected>
#include <filesystem>
#include <string_view>
#include <system_error>
#include <utility>

namespace NVLib::FileSystem {

    namespace {

        bool isValidNamePart(std::string_view part) noexcept
        {
            return !part.contains('/') && !part.contains('\0');
        }

        /// The absolute folder of a temporary: `folder`, or the temporary folder when empty; `invalid_argument` when the
        /// prefix or the suffix is not a plain name part.
        std::expected<std::filesystem::path, std::error_code> parentFolder(const std::filesystem::path& folder, std::string_view prefix,
                                                                           std::string_view suffix)
        {
            if (!isValidNamePart(prefix) || !isValidNamePart(suffix))
                return std::unexpected(std::make_error_code(std::errc::invalid_argument));

            std::error_code error;
            // Absolute, so that a change of the current folder never makes the object remove another file.
            std::filesystem::path parent = folder.empty() ? std::filesystem::temp_directory_path(error) : std::filesystem::absolute(folder, error);
            if (error)
                return std::unexpected(error);
            return parent;
        }

        void removeAll(const std::filesystem::path& path) noexcept
        {
            if (path.empty())
                return;
            std::error_code ignored;
            std::filesystem::remove_all(path, ignored);
        }

    }

    // ── TemporaryDirectory ───────────────────────────────────────────────────────────────────────

    std::expected<TemporaryDirectory, std::error_code> TemporaryDirectory::create(const TemporaryDirectoryOptions& options)
    {
        const std::expected<std::filesystem::path, std::error_code> parent = parentFolder(options.folder, options.prefix, "");
        if (!parent)
            return std::unexpected(parent.error());
        std::expected<std::filesystem::path, std::error_code> path = detail::createUniqueDirectory(*parent, options.prefix);
        if (!path)
            return std::unexpected(path.error());
        return TemporaryDirectory(std::move(*path));
    }

    TemporaryDirectory& TemporaryDirectory::operator=(TemporaryDirectory&& other) noexcept
    {
        if (this != &other) {
            removeAll(_path);
            _path = std::exchange(other._path, {});
        }
        return *this;
    }

    TemporaryDirectory::~TemporaryDirectory()
    {
        removeAll(_path);
    }

    // ── TemporaryFile ────────────────────────────────────────────────────────────────────────────

    std::expected<TemporaryFile, std::error_code> TemporaryFile::create(const TemporaryFileOptions& options)
    {
        const std::expected<std::filesystem::path, std::error_code> parent = parentFolder(options.folder, options.prefix, options.suffix);
        if (!parent)
            return std::unexpected(parent.error());
        std::expected<detail::UniqueFile, std::error_code> created = detail::createUniqueFile(*parent, options.prefix, options.suffix);
        if (!created)
            return std::unexpected(created.error());
        return TemporaryFile(std::move(created->path));   // the file closes here: nothing was written, an error of close() loses nothing
    }

    TemporaryFile& TemporaryFile::operator=(TemporaryFile&& other) noexcept
    {
        if (this != &other) {
            removeAll(_path);
            _path = std::exchange(other._path, {});
        }
        return *this;
    }

    TemporaryFile::~TemporaryFile()
    {
        removeAll(_path);
    }

    std::expected<void, std::error_code> TemporaryFile::persist(const std::filesystem::path& destination, std::filesystem::perms permissions)
    {
        const std::expected<std::filesystem::perms, std::error_code> replacement = detail::replacementPermissions(destination, permissions);
        if (!replacement)
            return std::unexpected(replacement.error());

        // ReadNoFollow: a symbolic link put in place of the file is refused, never followed to another file.
        std::expected<detail::NativeFile, std::error_code> file = detail::NativeFile::open(_path, detail::OpenMode::ReadNoFollow);
        if (!file)
            return std::unexpected(file.error());
        std::error_code error = file->commit(*replacement);
        if (!error)
            std::filesystem::rename(_path, destination, error);
        if (error)
            return std::unexpected(error);

        _path.clear();   // renamed: the file belongs to `destination`
        if (const std::error_code folderError = detail::syncFolderOf(destination))
            return std::unexpected(folderError);
        return {};
    }
}
