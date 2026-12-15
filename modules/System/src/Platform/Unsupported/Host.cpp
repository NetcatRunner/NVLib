#include "Platform/Host.hpp"

#include <NVLib/System/Platform.hpp>

#include <chrono>
#include <optional>
#include <string>

namespace NVLib::System::detail {

    std::optional<std::string> systemName()
    {
        return std::nullopt;
    }

    std::optional<std::string> systemVersion()
    {
        return std::nullopt;
    }

    std::optional<std::string> kernelRelease()
    {
        return std::nullopt;
    }

    Architecture machine() noexcept
    {
        return Architecture::Unknown;
    }

    std::optional<std::string> nodeName()
    {
        return std::nullopt;
    }

    std::optional<User> currentUser()
    {
        return std::nullopt;
    }

    std::optional<std::chrono::seconds> timeSinceBoot()
    {
        return std::nullopt;
    }
}
