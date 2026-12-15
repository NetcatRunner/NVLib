#include "Platform/Cpu.hpp"

#include <NVLib/String/Parse.hpp>
#include <NVLib/String/Split.hpp>
#include <NVLib/String/Trim.hpp>

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <sched.h>

namespace NVLib::System::detail {

    namespace {

        /// The rest of the first line of the file `path` that starts with `prefix`, or `std::nullopt`.
        std::optional<std::string> lineAfter(const std::filesystem::path& path, std::string_view prefix = "")
        {
            std::ifstream file(path);
            for (std::string line; std::getline(file, line);) {
                if (line.starts_with(prefix))
                    return line.substr(prefix.size());
            }
            return std::nullopt;
        }

        /// The smallest of two limits, where `std::nullopt` is no limit.
        std::optional<std::size_t> smallest(std::optional<std::size_t> left, std::optional<std::size_t> right)
        {
            return left && right ? std::min(left, right) : left.or_else([right] { return right; });
        }

        /// The CPUs that the quota of the cgroup `folder` allows, rounded up: `150000 100000` gives 2, `max 100000` no limit.
        std::optional<std::size_t> quotaLimit(const std::filesystem::path& folder)
        {
            const std::string line = lineAfter(folder / "cpu.max").value_or("");
            const std::vector<std::string_view> parts = String::split(line, " ");
            if (parts.size() != 2)
                return std::nullopt;

            const auto quota = String::parseNumber<std::size_t>(parts[0]);
            const auto period = String::parseNumber<std::size_t>(parts[1]);
            if (!quota || !period || *period == 0)
                return std::nullopt;
            return (*quota / *period) + (*quota % *period == 0 ? 0 : 1);
        }
    }

    std::optional<std::size_t> allowedCpuCount()
    {
        std::optional<std::size_t> limit;

        constexpr std::size_t kLastSize = 64;   // 65,536 CPUs
        for (std::size_t size = 1; size <= kLastSize; size *= 2) {
            std::vector<cpu_set_t> mask(size);
            const std::size_t bytes = size * sizeof(cpu_set_t);
            if (::sched_getaffinity(0, bytes, mask.data()) == 0) {
                limit = CPU_COUNT_S(bytes, mask.data());
                break;
            }
            if (errno != EINVAL)
                break;
        }

        const std::filesystem::path group = lineAfter("/proc/self/cgroup", "0::").value_or("");
        std::filesystem::path folder = "/sys/fs/cgroup";
        limit = smallest(limit, quotaLimit(folder));
        for (const std::filesystem::path& name : group.relative_path()) {
            folder /= name;
            limit = smallest(limit, quotaLimit(folder));
        }

        return limit;
    }

    std::optional<std::size_t> coreCount()
    {
        // The CPUs of one core have the same list of siblings. The pair (package, core) is not unique on some ARM processors.
        std::set<std::string> cores;
        std::error_code error;
        std::filesystem::directory_iterator cpu("/sys/devices/system/cpu", error);
        for (; !error && cpu != std::filesystem::directory_iterator(); cpu.increment(error)) {
            if (auto siblings = lineAfter(cpu->path() / "topology" / "thread_siblings_list"))
                cores.insert(*std::move(siblings));
        }
        return cores.empty() ? std::nullopt : std::optional(cores.size());
    }

    std::optional<std::string> processorName()
    {
        const std::string name = String::trimCopy(lineAfter("/proc/cpuinfo", "model name").value_or(""), " \t:");
        return name.empty() ? std::nullopt : std::optional(name);
    }
}
