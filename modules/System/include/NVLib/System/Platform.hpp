/// @file
/// @brief The operating system and the processor the code is compiled for.
#pragma once

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#include <cstdint>
#include <string_view>

namespace NVLib::System {

    /// An operating system.
    enum class OperatingSystem : std::uint8_t {
        Unknown,   ///< Any other system.
        Linux,     ///< Linux, except Android.
        Android,   ///< Android.
        Windows,   ///< Windows, 32 or 64 bits.
        MacOS,     ///< macOS.
        IOS,       ///< iOS and Apple's other mobile systems (iPadOS, tvOS, watchOS, visionOS).
        FreeBSD,   ///< FreeBSD.
    };

    /// A processor architecture.
    enum class Architecture : std::uint8_t {
        Unknown,   ///< Any other processor.
        X86,       ///< 32-bit x86.
        X64,       ///< 64-bit x86: x86-64, AMD64.
        Arm,       ///< 32-bit ARM.
        Arm64,     ///< 64-bit ARM: AArch64, Apple silicon.
        RiscV64,   ///< 64-bit RISC-V.
    };

    namespace detail {

        // Android before Linux and iOS before macOS: Android also defines __linux__, iOS also __APPLE__.
        [[nodiscard]] consteval OperatingSystem compiledOperatingSystem() noexcept
        {
#if defined(__ANDROID__)
            return OperatingSystem::Android;
#elif defined(__linux__)
            return OperatingSystem::Linux;
#elif defined(_WIN32)
            return OperatingSystem::Windows;
#elif defined(__APPLE__) && defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE
            return OperatingSystem::IOS;
#elif defined(__APPLE__)
            return OperatingSystem::MacOS;
#elif defined(__FreeBSD__)
            return OperatingSystem::FreeBSD;
#else
            return OperatingSystem::Unknown;
#endif
        }

        [[nodiscard]] consteval Architecture compiledArchitecture() noexcept
        {
#if defined(__x86_64__) || defined(_M_X64)
            return Architecture::X64;
#elif defined(__i386__) || defined(_M_IX86)
            return Architecture::X86;
#elif defined(__aarch64__) || defined(_M_ARM64)
            return Architecture::Arm64;
#elif defined(__arm__) || defined(_M_ARM)
            return Architecture::Arm;
#elif defined(__riscv) && defined(__riscv_xlen) && __riscv_xlen == 64
            return Architecture::RiscV64;
#else
            return Architecture::Unknown;
#endif
        }
    }

    /// @name The platform at compile time
    /// The target of the build, not the machine it runs on: `if constexpr (kOperatingSystem == OperatingSystem::Windows)`
    /// replaces an `#if`.
    /// @{

    /// The operating system of the build, or `OperatingSystem::Unknown`.
    inline constexpr OperatingSystem kOperatingSystem = detail::compiledOperatingSystem();

    /// The processor of the build, or `Architecture::Unknown`.
    inline constexpr Architecture kArchitecture = detail::compiledArchitecture();

    /// Whether kOperatingSystem is POSIX: Linux, Android, macOS, iOS or FreeBSD.
    inline constexpr bool kIsPosix = kOperatingSystem == OperatingSystem::Linux || kOperatingSystem == OperatingSystem::Android
                                  || kOperatingSystem == OperatingSystem::MacOS || kOperatingSystem == OperatingSystem::IOS
                                  || kOperatingSystem == OperatingSystem::FreeBSD;

    /// @}

    /// @name Names
    /// @{

    /// The name of `system` (`"Linux"`, `"macOS"`…), or `"unknown"`, also for a value outside the enumeration.
    [[nodiscard]] constexpr std::string_view toString(OperatingSystem system) noexcept
    {
        using enum OperatingSystem;
        switch (system) {
            case Linux: return "Linux";
            case Android: return "Android";
            case Windows: return "Windows";
            case MacOS: return "macOS";
            case IOS: return "iOS";
            case FreeBSD: return "FreeBSD";
            case Unknown: break;
        }
        return "unknown";
    }

    /// The name of `architecture` (`"x86-64"`, `"arm64"`…), or `"unknown"`, also for a value outside the enumeration.
    [[nodiscard]] constexpr std::string_view toString(Architecture architecture) noexcept
    {
        using enum Architecture;
        switch (architecture) {
            case X86: return "x86";
            case X64: return "x86-64";
            case Arm: return "arm";
            case Arm64: return "arm64";
            case RiscV64: return "riscv64";
            case Unknown: break;
        }
        return "unknown";
    }

    /// @}
}
