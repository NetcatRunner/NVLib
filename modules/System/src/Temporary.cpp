#include <NVLib/System/Temporary.hpp>

#include <cerrno>
#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#if defined(__linux__)
#include <fcntl.h>    // O_CLOEXEC
#include <stdlib.h>   // NOLINT(modernize-deprecated-headers): mkdtemp() and mkostemps() are POSIX and GNU, in <stdlib.h> only
#include <unistd.h>   // close()
#endif

namespace NVLib::System {

    namespace {

        bool isValidNamePart(std::string_view part) noexcept
        {
            return !part.contains('/') && !part.contains('\0');
        }

        /// The path `prefix` + `XXXXXX` + `suffix` in the temporary folder: the system replaces the `X` with a unique name.
        std::expected<std::string, std::error_code> nameTemplate(std::string_view prefix, std::string_view suffix)
        {
            if (!isValidNamePart(prefix) || !isValidNamePart(suffix))
                return std::unexpected(std::make_error_code(std::errc::invalid_argument));

            std::error_code error;
            const std::filesystem::path folder = std::filesystem::temp_directory_path(error);
            if (error)
                return std::unexpected(error);

            std::string name(prefix);
            name += "XXXXXX";
            name += suffix;
            return (folder / name).string();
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

    std::expected<TemporaryDirectory, std::error_code> TemporaryDirectory::create(std::string_view prefix)
    {
        std::expected<std::string, std::error_code> name = nameTemplate(prefix, "");
        if (!name)
            return std::unexpected(name.error());
#if defined(__linux__)
        if (::mkdtemp(name->data()) == nullptr)
            return std::unexpected(std::error_code(errno, std::generic_category()));
        return TemporaryDirectory(std::filesystem::path(std::move(*name)));
#else
        return std::unexpected(std::make_error_code(std::errc::function_not_supported));
#endif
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

    std::expected<TemporaryFile, std::error_code> TemporaryFile::create(std::string_view prefix, std::string_view suffix)
    {
        std::expected<std::string, std::error_code> name = nameTemplate(prefix, suffix);
        if (!name)
            return std::unexpected(name.error());
#if defined(__linux__)
        if (!std::in_range<int>(suffix.size()))
            return std::unexpected(std::make_error_code(std::errc::filename_too_long));
        // O_CLOEXEC: a process started meanwhile by another thread does not inherit the file.
        const int file = ::mkostemps(name->data(), static_cast<int>(suffix.size()), O_CLOEXEC);
        if (file == -1)
            return std::unexpected(std::error_code(errno, std::generic_category()));
        ::close(file);
        return TemporaryFile(std::filesystem::path(std::move(*name)));
#else
        return std::unexpected(std::make_error_code(std::errc::function_not_supported));
#endif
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
}
