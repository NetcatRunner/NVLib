#include <NVLib/System/Host.hpp>

#include "Platform/Host.hpp"

#include <NVLib/System/Platform.hpp>

#include <chrono>
#include <optional>
#include <string>

namespace NVLib::System {

    std::optional<std::string> osName()
    {
        return detail::systemName();
    }

    std::optional<std::string> osVersion()
    {
        return detail::systemVersion();
    }

    std::optional<std::string> kernelVersion()
    {
        return detail::kernelRelease();
    }

    Architecture machineArchitecture() noexcept
    {
        return detail::machine();
    }

    std::optional<std::string> hostName()
    {
        return detail::nodeName();
    }

    std::optional<std::string> userName()
    {
        return detail::currentUser().transform([](const detail::User& user) { return user.name; });
    }

    std::optional<std::chrono::seconds> uptime()
    {
        return detail::timeSinceBoot();
    }
}
