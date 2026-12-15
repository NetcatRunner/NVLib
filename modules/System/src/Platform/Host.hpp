/// @file
/// @brief The system calls of Host.cpp. Private: one implementation per system, in its folder.
#pragma once

#include <NVLib/System/Platform.hpp>

#include <chrono>
#include <filesystem>
#include <optional>
#include <string>

namespace NVLib::System::detail {

    struct User final {
        std::string name;
        std::filesystem::path home;
    };

    // `std::nullopt` when unknown.

    /// The name of the system, with its version.
    [[nodiscard]] std::optional<std::string> systemName();

    /// The version of the system.
    [[nodiscard]] std::optional<std::string> systemVersion();

    /// The version of the kernel.
    [[nodiscard]] std::optional<std::string> kernelRelease();

    /// The processor of the machine, or `Architecture::Unknown`.
    [[nodiscard]] Architecture machine() noexcept;

    /// The name of the machine.
    [[nodiscard]] std::optional<std::string> nodeName();

    /// The effective user, as the password database describes it.
    [[nodiscard]] std::optional<User> currentUser();

    /// The time since the machine started, suspend included.
    [[nodiscard]] std::optional<std::chrono::seconds> timeSinceBoot();
}
