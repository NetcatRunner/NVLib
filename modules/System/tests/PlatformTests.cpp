#include <NVLib/System/Platform.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

namespace System = NVLib::System;

namespace {

    using Os = System::OperatingSystem;
    using Arch = System::Architecture;

    constexpr std::array kOperatingSystems = {Os::Unknown, Os::Linux, Os::Android, Os::Windows, Os::MacOS, Os::IOS, Os::FreeBSD};
    constexpr std::array kArchitectures = {Arch::Unknown, Arch::X86, Arch::X64, Arch::Arm, Arch::Arm64, Arch::RiscV64};

    /// Whether `names` holds no name twice.
    template <std::size_t N>
    constexpr bool allDifferent(std::array<std::string_view, N> names)
    {
        std::ranges::sort(names);
        return std::ranges::adjacent_find(names) == names.end();
    }

}

// ── Compile time: the constants and toString() are constexpr ─────────────────────────────────────

static_assert(System::toString(Os::MacOS) == "macOS");
static_assert(System::toString(Arch::X64) == "x86-64");
static_assert(System::toString(Os::Unknown) == "unknown");
static_assert(System::toString(Arch::Unknown) == "unknown");
static_assert(!System::toString(System::kOperatingSystem).empty());
static_assert(!System::toString(System::kArchitecture).empty());

// ── The platform of the build ───────────────────────────────────────────────────────────────────

TEST(SystemPlatformTests, DetectsLinuxOnX64)
{
#if defined(__linux__) && !defined(__ANDROID__) && defined(__x86_64__)
    EXPECT_EQ(System::toString(System::kOperatingSystem), "Linux");
    EXPECT_EQ(System::toString(System::kArchitecture), "x86-64");
    EXPECT_TRUE(System::kIsPosix);
#else
    GTEST_SKIP() << "the CI builds for Linux x86-64";
#endif
}

TEST(SystemPlatformTests, IsPosixOnThePosixSystemsOnly)
{
    constexpr Os kSystem = System::kOperatingSystem;
    constexpr bool kExpected = kSystem == Os::Linux || kSystem == Os::Android || kSystem == Os::MacOS || kSystem == Os::IOS
                            || kSystem == Os::FreeBSD;
    EXPECT_EQ(System::kIsPosix, kExpected);
}

// ── toString() ──────────────────────────────────────────────────────────────────────────────────

TEST(SystemPlatformTests, NamesEveryOperatingSystem)
{
    EXPECT_EQ(System::toString(Os::Unknown), "unknown");
    EXPECT_EQ(System::toString(Os::Linux), "Linux");
    EXPECT_EQ(System::toString(Os::Android), "Android");
    EXPECT_EQ(System::toString(Os::Windows), "Windows");
    EXPECT_EQ(System::toString(Os::MacOS), "macOS");
    EXPECT_EQ(System::toString(Os::IOS), "iOS");
    EXPECT_EQ(System::toString(Os::FreeBSD), "FreeBSD");
}

TEST(SystemPlatformTests, NamesEveryArchitecture)
{
    EXPECT_EQ(System::toString(Arch::Unknown), "unknown");
    EXPECT_EQ(System::toString(Arch::X86), "x86");
    EXPECT_EQ(System::toString(Arch::X64), "x86-64");
    EXPECT_EQ(System::toString(Arch::Arm), "arm");
    EXPECT_EQ(System::toString(Arch::Arm64), "arm64");
    EXPECT_EQ(System::toString(Arch::RiscV64), "riscv64");
}

TEST(SystemPlatformTests, GivesEachValueItsOwnName)
{
    std::array<std::string_view, kOperatingSystems.size()> systemNames{};
    std::ranges::transform(kOperatingSystems, systemNames.begin(), [](Os system) { return System::toString(system); });
    EXPECT_TRUE(allDifferent(systemNames));

    std::array<std::string_view, kArchitectures.size()> architectureNames{};
    std::ranges::transform(kArchitectures, architectureNames.begin(), [](Arch architecture) { return System::toString(architecture); });
    EXPECT_TRUE(allDifferent(architectureNames));
}

TEST(SystemPlatformTests, NamesAValueOutsideTheEnumerationUnknown)
{
    EXPECT_EQ(System::toString(static_cast<Os>(200)), "unknown");
    EXPECT_EQ(System::toString(static_cast<Arch>(200)), "unknown");
}
