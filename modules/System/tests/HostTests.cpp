#include <NVLib/System/Host.hpp>

#include <NVLib/System/Platform.hpp>

#include <gtest/gtest.h>

#if defined(__linux__)
#include "Support.hpp"

#include <array>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include <pwd.h>
#include <stdlib.h>   // NOLINT(modernize-deprecated-headers): setenv() is POSIX, in <stdlib.h> only
#include <sys/personality.h>
#include <sys/utsname.h>
#include <unistd.h>
#endif

namespace System = NVLib::System;

#if defined(__linux__)

namespace Tests = NVLib::System::Tests;

// ── This machine, compared with other sources ───────────────────────────────────────────────────

TEST(SystemHostTests, NamesTheKernel)
{
    utsname names{};
    ASSERT_EQ(::uname(&names), 0);
    EXPECT_EQ(System::kernelVersion(), names.release);
}

TEST(SystemHostTests, NamesTheMachine)
{
    constexpr std::size_t kSize = 256;

    std::array<char, kSize> name{};
    ASSERT_EQ(::gethostname(name.data(), name.size()), 0);
    EXPECT_EQ(System::hostName(), name.data());
}

TEST(SystemHostTests, NamesTheUserWhateverTheEnvironment)
{
    const passwd* const user = ::getpwuid(::geteuid());   // NOLINT(concurrency-mt-unsafe): the tests have one thread
    if (user == nullptr)
        GTEST_SKIP() << "this user is not in the password database";
    const std::string name = user->pw_name;

    Tests::runInChild([&name] {
        ::setenv("USER", "someone-else", 1);      // NOLINT(concurrency-mt-unsafe): the tests have one thread
        ::setenv("LOGNAME", "someone-else", 1);   // NOLINT(concurrency-mt-unsafe): the tests have one thread
        EXPECT_EQ(System::userName(), name);
    });
}

TEST(SystemHostTests, CountsTheTimeSinceTheStart)
{
    // steady_clock also starts with Linux, but stops during a suspend.
    const auto awake = std::chrono::floor<std::chrono::seconds>(std::chrono::steady_clock::now().time_since_epoch());
    const auto uptime = System::uptime().value_or(std::chrono::seconds(0));

    EXPECT_GT(uptime, std::chrono::seconds(0));
    EXPECT_GE(uptime, awake);
}

TEST(SystemHostTests, KnowsTheProcessorOfTheMachine)
{
    if constexpr (System::kArchitecture == System::Architecture::X64) {
        EXPECT_EQ(System::machineArchitecture(), System::Architecture::X64);

        Tests::runInChild([] {
            ::personality(PER_LINUX32);   // Linux answers to this process as to a 32-bit one
            EXPECT_EQ(System::machineArchitecture(), System::Architecture::X86);
        });
    }
    else {
        GTEST_SKIP() << "only an x86-64 machine is known here";
    }
}

TEST(SystemHostTests, NamesTheSystem)
{
    if (!std::filesystem::exists("/etc/os-release"))
        GTEST_SKIP() << "this system does not describe itself";

    EXPECT_FALSE(System::osName().value_or("").empty());
    EXPECT_NE(System::osVersion(), "");   // a version, or none
}

// ── Other machines ──────────────────────────────────────────────────────────────────────────────

namespace {

    /// Expects osName() to be `name` and osVersion() to be `version` with this text of `os-release`.
    void expectSystem(std::string_view osRelease, std::optional<std::string_view> name, std::optional<std::string_view> version)
    {
        SCOPED_TRACE(osRelease);
        Tests::runOnMachine({{.path = "etc/os-release", .text = osRelease}}, [name, version] {
            EXPECT_EQ(System::osName(), name);
            EXPECT_EQ(System::osVersion(), version);
        });
    }

}

TEST(SystemHostTests, ReadsTheDescriptionOfSeveralSystems)
{
    expectSystem("PRETTY_NAME=\"Ubuntu 24.04.1 LTS\"\nNAME=\"Ubuntu\"\nVERSION_ID=\"24.04\"\nVERSION=\"24.04.1 LTS\"\n", "Ubuntu 24.04.1 LTS", "24.04");
    expectSystem("PRETTY_NAME=\"Debian GNU/Linux 12 (bookworm)\"\nNAME=\"Debian GNU/Linux\"\nVERSION_ID=\"12\"\n", "Debian GNU/Linux 12 (bookworm)", "12");
    expectSystem("NAME=\"Alpine Linux\"\nID=alpine\nVERSION_ID=3.20.3\nPRETTY_NAME=\"Alpine Linux v3.20\"\n", "Alpine Linux v3.20", "3.20.3");
    expectSystem("NAME=\"Arch Linux\"\nPRETTY_NAME=\"Arch Linux\"\nID=arch\nBUILD_ID=rolling\n", "Arch Linux", std::nullopt);
}

TEST(SystemHostTests, ReadsAValueAsAShellDoes)
{
    expectSystem("NAME='Alpine Linux'\n", "Alpine Linux", std::nullopt);   // no PRETTY_NAME
    expectSystem(R"(PRETTY_NAME="say \"hi\" \$5 \\ \n")", R"(say "hi" $5 \ \n)", std::nullopt);
    expectSystem(R"(PRETTY_NAME='a \" b')", R"(a \" b)", std::nullopt);
    expectSystem("# PRETTY_NAME=comment\n\n  PRETTY_NAME=plain  \r\nVERSION_ID=1\nVERSION_ID=2\n", "plain", "2");
}

TEST(SystemHostTests, IgnoresAnEmptyOrMalformedValue)
{
    expectSystem("PRETTY_NAME=\"\"\nNAME=Name\nVERSION_ID=\n", "Name", std::nullopt);
    expectSystem("PRETTY_NAME\nMY_NAME=x\nname=x\nNAME =x\n", std::nullopt, std::nullopt);
    expectSystem("PRETTY_NAME=\"\nVERSION_ID=\"1'\n", "\"", "\"1'");   // quotes that do not match stay
}

TEST(SystemHostTests, ReadsTheOtherPlaceOfTheDescription)
{
    Tests::runOnMachine({{.path = "usr/lib/os-release", .text = "NAME=Other\n"}}, [] { EXPECT_EQ(System::osName(), "Other"); });
    Tests::runOnMachine({{.path = "etc/os-release", .text = "NAME=First\n"}, {.path = "usr/lib/os-release", .text = "NAME=Other\n"}},
                        [] { EXPECT_EQ(System::osName(), "First"); });
}

TEST(SystemHostTests, GivesNothingForAUserWithoutAName)
{
    // 65534: the user of a new namespace.
    Tests::runOnMachine({{.path = "etc/passwd", .text = "nobody:x:65534:65534::/:/bin/sh\n"}}, [] { EXPECT_EQ(System::userName(), "nobody"); });
    Tests::runOnMachine({{.path = "etc/passwd", .text = "root:x:0:0::/root:/bin/sh\n"}}, [] { EXPECT_EQ(System::userName(), std::nullopt); });
}

TEST(SystemHostTests, KnowsTheKernelWithoutAnyFile)
{
    Tests::runOnMachine({}, [] {
        EXPECT_EQ(System::osName(), std::nullopt);
        EXPECT_EQ(System::osVersion(), std::nullopt);
        EXPECT_EQ(System::userName(), std::nullopt);
        EXPECT_TRUE(System::kernelVersion());
        EXPECT_TRUE(System::hostName());
        EXPECT_TRUE(System::uptime());
    });
}

#endif
