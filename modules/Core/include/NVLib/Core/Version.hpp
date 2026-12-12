/// @file
/// @brief The version of NVLib: the one a client was compiled against (headers) and the one it runs with (binary).
#pragma once

#include <NVLib/Core/Export.hpp>
#include <NVLib/Core/VersionConfig.hpp>

#include <cstdint>
#include <string_view>

namespace NVLib {

    // ── The version a client was compiled against (headers) ──────────────────────────────────
    [[nodiscard]] constexpr std::uint32_t versionMajor() noexcept { return NVLIB_VERSION_MAJOR; }   ///< Major, from the headers.
    [[nodiscard]] constexpr std::uint32_t versionMinor() noexcept { return NVLIB_VERSION_MINOR; }   ///< Minor, from the headers.
    [[nodiscard]] constexpr std::uint32_t versionPatch() noexcept { return NVLIB_VERSION_PATCH; }   ///< Patch, from the headers.

    // ── The version the library was built with (a shared build or a plugin may differ) ───────
    [[nodiscard]] NVLIB_CORE_API std::string_view versionString() noexcept;   ///< "1.4.2", from the binary.
    /// "NVLib 1.4.2 (GCC, RelWithDebInfo)", from the binary: the first line of the log, --version, crash reports.
    [[nodiscard]] NVLIB_CORE_API std::string_view buildDescription() noexcept;

}
