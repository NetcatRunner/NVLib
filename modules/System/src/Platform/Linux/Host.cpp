#include "Platform/Host.hpp"

#include <NVLib/String/Trim.hpp>
#include <NVLib/System/Platform.hpp>

#include <cerrno>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <pwd.h>
#include <sys/utsname.h>
#include <time.h>   // NOLINT(modernize-deprecated-headers): clock_gettime() is POSIX, in <time.h> only
#include <unistd.h>

namespace NVLib::System::detail {

    // ── The system ───────────────────────────────────────────────────────────────────────────────

    namespace {

        /// `value` without the quotes of a shell and its escapes: `"say \"hi\""` gives `say "hi"`.
        std::string unquoted(std::string_view value)
        {
            constexpr std::string_view kQuotes = "\"'";
            constexpr std::string_view kEscaped = "\"$`\\";   // after a backslash, between double quotes

            if (value.size() < 2 || !kQuotes.contains(value.front()) || value.back() != value.front())
                return std::string(value);
            const bool hasEscapes = value.front() == '"';
            value = value.substr(1, value.size() - 2);

            std::string text;
            for (std::size_t index = 0; index < value.size(); ++index) {
                if (hasEscapes && value[index] == '\\' && index + 1 < value.size() && kEscaped.contains(value[index + 1]))
                    ++index;
                text += value[index];
            }
            return text;
        }

        /// The value of the line that starts with `key` in `os-release`, or `std::nullopt` when it is missing or empty.
        std::optional<std::string> osRelease(std::string_view key)
        {
            std::ifstream file("/etc/os-release");
            if (!file)
                file.open("/usr/lib/os-release");

            std::string value;
            for (std::string line; std::getline(file, line);) {
                const std::string_view text = String::trimView(line);
                if (text.starts_with(key))
                    value = unquoted(text.substr(key.size()));   // the last one wins, as in a shell
            }
            return value.empty() ? std::nullopt : std::optional(value);
        }

        std::optional<utsname> kernel() noexcept
        {
            utsname names{};
            return ::uname(&names) == 0 ? std::optional(names) : std::nullopt;
        }

    }

    std::optional<std::string> systemName()
    {
        return osRelease("PRETTY_NAME=").or_else([] { return osRelease("NAME="); });
    }

    std::optional<std::string> systemVersion()
    {
        return osRelease("VERSION_ID=");
    }

    std::optional<std::string> kernelRelease()
    {
        return kernel().transform([](const utsname& names) { return std::string(std::data(names.release)); });
    }

    // ── The machine ──────────────────────────────────────────────────────────────────────────────

    Architecture machine() noexcept
    {
        using enum Architecture;

        const std::optional<utsname> names = kernel();
        const std::string_view name = names ? std::string_view(std::data(names->machine)) : std::string_view();
        if (name == "x86_64")
            return X64;
        if (name == "i386" || name == "i486" || name == "i586" || name == "i686")
            return X86;
        if (name == "aarch64" || name == "arm64")
            return Arm64;
        if (name.starts_with("arm"))   // armv7l, armv6l…
            return Arm;
        return name == "riscv64" ? RiscV64 : Unknown;
    }

    std::optional<std::string> nodeName()
    {
        return kernel().transform([](const utsname& names) { return std::string(std::data(names.nodename)); });
    }

    std::optional<std::chrono::seconds> timeSinceBoot()
    {
        // std::chrono::steady_clock stops during a suspend.
        timespec time{};
        if (::clock_gettime(CLOCK_BOOTTIME, &time) == -1)   // NOLINT(misc-include-cleaner): from <time.h>, which the check misses
            return std::nullopt;
        return std::chrono::seconds(time.tv_sec);
    }

    // ── The user ─────────────────────────────────────────────────────────────────────────────────

    std::optional<User> currentUser()
    {
        constexpr std::size_t kFirstSize = 1024;
        constexpr std::size_t kLastSize = kFirstSize * 1024;

        for (std::size_t size = kFirstSize; size <= kLastSize; size *= 2) {
            std::vector<char> buffer(size);   // holds the strings of `user`
            passwd user{};
            passwd* found = nullptr;   // NOLINT(misc-const-correctness): getpwuid_r() takes a passwd**
            if (::getpwuid_r(::geteuid(), &user, buffer.data(), buffer.size(), &found) == ERANGE)
                continue;
            if (found == nullptr)
                return std::nullopt;
            return User{.name = found->pw_name, .home = found->pw_dir};
        }
        return std::nullopt;
    }
}
