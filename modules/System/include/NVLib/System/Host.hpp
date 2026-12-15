/// @file
/// @brief The machine a program runs on: its system, its name, its user and its uptime.
#pragma once

#include <NVLib/System/Export.hpp>
#include <NVLib/System/Platform.hpp>

#include <chrono>
#include <optional>
#include <string>

namespace NVLib::System {

    /// @name The host
    /// For a log, a bug report or a `--version`. Read at each call. `std::nullopt` when unknown.
    /// Implemented on Linux; elsewhere, everything is unknown.
    /// @{

    /// The name of the system, with its version if it has one: `"Ubuntu 24.04.1 LTS"`.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::string> osName();

    /// The version of the system: `"24.04"`. `std::nullopt` for a system without versions, as Arch Linux.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::string> osVersion();

    /// The version of the kernel: `"6.8.0-49-generic"`.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::string> kernelVersion();

    /// The processor of the machine, or `Architecture::Unknown`. Not always kArchitecture, the one of the build: a 32-bit
    /// program can run on a 64-bit machine.
    [[nodiscard]] NVLIB_SYSTEM_API Architecture machineArchitecture() noexcept;

    /// The name of the machine, `"build-01"`, without a DNS lookup.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::string> hostName();

    /// The name of the effective user, from the password database and not from `$USER`, which anyone can set.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::string> userName();

    /// The time since the machine started, suspend included.
    [[nodiscard]] NVLIB_SYSTEM_API std::optional<std::chrono::seconds> uptime();

    /// @}
}
