#include "Platform/Paths.hpp"

#include "Platform/Environment.hpp"
#include "Platform/Host.hpp"

#include <expected>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>

namespace NVLib::System::detail {

    // ── The running executable ───────────────────────────────────────────────────────────────────

    std::expected<std::filesystem::path, std::error_code> executableFile()
    {
        return "/proc/self/exe";   // the link of the kernel to the running executable
    }

    // ── The folders of the user ──────────────────────────────────────────────────────────────────

    namespace {

        /// `path` without its trailing separator, or `std::nullopt` when it is not absolute.
        std::optional<std::filesystem::path> absolutePath(const std::filesystem::path& path)
        {
            if (!path.is_absolute())
                return std::nullopt;
            return path.has_filename() ? path : path.parent_path();   // "/home/user/" gives "/home/user"
        }

        std::optional<std::filesystem::path> home()
        {
            return absolutePath(variable("HOME").value_or("")).or_else([] {   // not set, as in a service
                return currentUser().and_then([](const User& user) { return absolutePath(user.home); });
            });
        }

        /// The variable `name`, or the folder `fallback` of the home folder.
        std::optional<std::filesystem::path> xdg(const std::string& name, const std::filesystem::path& fallback)
        {
            return absolutePath(variable(name).value_or("")).or_else([&fallback] {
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
