#include "Platform/Paths.hpp"

#include "Platform/Environment.hpp"

#include <cerrno>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

#include <pwd.h>
#include <unistd.h>

namespace NVLib::System::detail {

    // ── The running executable ───────────────────────────────────────────────────────────────────

    std::expected<std::filesystem::path, std::error_code> executableFile()
    {
        return "/proc/self/exe";   // the link of the kernel to the running executable
    }

    // ── The folders of the user ──────────────────────────────────────────────────────────────────

    namespace {

        /// `path` without its trailing separator, or `std::nullopt` when it is not absolute.
        std::optional<std::filesystem::path> absolute(const std::filesystem::path& path)
        {
            if (!path.is_absolute())
                return std::nullopt;
            return path.has_filename() ? path : path.parent_path();   // "/home/user/" gives "/home/user"
        }

        /// The home folder of the password database, for a service without `HOME`.
        std::optional<std::filesystem::path> homeInPasswordDatabase()
        {
            constexpr std::size_t kFirstSize = 1024;
            constexpr std::size_t kLastSize = kFirstSize * 1024;

            for (std::size_t size = kFirstSize; size <= kLastSize; size *= 2) {
                std::vector<char> buffer(size);   // holds the strings of `user`
                passwd user{};
                passwd* found = nullptr;   // NOLINT(misc-const-correctness): getpwuid_r() takes a passwd**
                if (::getpwuid_r(::geteuid(), &user, buffer.data(), buffer.size(), &found) == ERANGE)
                    continue;
                return found == nullptr ? std::nullopt : absolute(found->pw_dir);
            }
            return std::nullopt;
        }

        std::optional<std::filesystem::path> home()
        {
            return absolute(variable("HOME").value_or("")).or_else(homeInPasswordDatabase);
        }

        /// The variable `name`, or the folder `fallback` of the home folder.
        std::optional<std::filesystem::path> xdg(const std::string& name, const std::filesystem::path& fallback)
        {
            return absolute(variable(name).value_or("")).or_else([&fallback] {
                return home().transform([&fallback](const std::filesystem::path& home) { return home / fallback; });
            });
        }

    }

    std::optional<std::filesystem::path> userDirectory(UserDirectory directory)
    {
        switch (directory) {
            case UserDirectory::Home: return home();
            case UserDirectory::Config: return xdg("XDG_CONFIG_HOME", ".config");
            case UserDirectory::Cache: return xdg("XDG_CACHE_HOME", ".cache");
            case UserDirectory::Data: return xdg("XDG_DATA_HOME", ".local/share");
            case UserDirectory::State: return xdg("XDG_STATE_HOME", ".local/state");
        }
        return std::nullopt;
    }
}
