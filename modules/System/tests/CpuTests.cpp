#include <NVLib/System/Cpu.hpp>

#include <NVLib/String/Trim.hpp>
#include <NVLib/System/Platform.hpp>

#include <gtest/gtest.h>

#if defined(__linux__)
#include "Support.hpp"

#include <cstddef>
#include <optional>
#include <string_view>

#include <sched.h>
#endif

namespace System = NVLib::System;

// ── cpuCount(), availableCpuCount(), physicalCoreCount() and cpuName() ──────────────────────────

TEST(SystemCpuTests, CountsAtLeastOneCpu)
{
    EXPECT_GE(System::cpuCount(), 1U);
    EXPECT_GE(System::availableCpuCount(), 1U);
    EXPECT_LE(System::availableCpuCount(), System::cpuCount());
}

TEST(SystemCpuTests, CountsThePhysicalCoresWhenTheSystemTellsThem)
{
    if (const auto cores = System::physicalCoreCount()) {
        EXPECT_GE(*cores, 1U);
        EXPECT_LE(*cores, System::cpuCount());
    }
}

TEST(SystemCpuTests, NamesTheProcessor)
{
    const auto name = System::cpuName();
    if constexpr (System::kOperatingSystem == System::OperatingSystem::Linux && System::kArchitecture == System::Architecture::X64) {
        EXPECT_TRUE(name);
    }
    if (name) {
        EXPECT_FALSE(name->empty());
        EXPECT_EQ(NVLib::String::trimView(*name), *name);
    }
}

// ── The limits of the process ───────────────────────────────────────────────────────────────────

#if defined(__linux__)

namespace Tests = NVLib::System::Tests;

TEST(SystemCpuTests, FollowsTheAffinityOfTheProcess)
{
    cpu_set_t before;
    CPU_ZERO(&before);
    if (::sched_getaffinity(0, sizeof(before), &before) == -1)
        GTEST_SKIP() << "this machine has more CPUs than a cpu_set_t";
    const std::size_t count = System::cpuCount();

    std::size_t first = 0;
    while (!CPU_ISSET(first, &before))
        ++first;
    cpu_set_t one;
    CPU_ZERO(&one);
    CPU_SET(first, &one);
    ASSERT_EQ(::sched_setaffinity(0, sizeof(one), &one), 0);
    const std::size_t available = System::availableCpuCount();
    const std::size_t total = System::cpuCount();
    ASSERT_EQ(::sched_setaffinity(0, sizeof(before), &before), 0);

    EXPECT_EQ(available, 1U);
    EXPECT_EQ(total, count);   // the machine, not the process
}

// ── Other machines ──────────────────────────────────────────────────────────────────────────────

namespace {

    constexpr Tests::File kManyCpus = {.path = "sys/devices/system/cpu/online", .text = "0-63\n"};

    /// Whether the quota of a test, 2 CPUs, is what limits this process.
    bool hasTwoCpus()
    {
        return System::availableCpuCount() >= 2;
    }

}

TEST(SystemCpuTests, FollowsTheSmallestQuotaOfTheCgroupAndItsParents)
{
    if (!hasTwoCpus())
        GTEST_SKIP() << "this process may use one CPU only";

    Tests::runOnMachine({kManyCpus,
                         {.path = "proc/self/cgroup", .text = "0::/app.slice/worker.service\n"},
                         {.path = "sys/fs/cgroup/app.slice/cpu.max", .text = "150000 100000\n"},
                         {.path = "sys/fs/cgroup/app.slice/worker.service/cpu.max", .text = "max 100000\n"}},
                        [] {
                            EXPECT_GT(System::cpuCount(), 2U);
                            EXPECT_EQ(System::availableCpuCount(), 2U);
                        });
}

TEST(SystemCpuTests, FollowsTheQuotaOfAContainer)
{
    if (!hasTwoCpus())
        GTEST_SKIP() << "this process may use one CPU only";

    // The path is the one of the host, not mounted in the container.
    Tests::runOnMachine({kManyCpus,
                         {.path = "proc/self/cgroup", .text = "0::/docker/0123abcd\n"},
                         {.path = "sys/fs/cgroup/cpu.max", .text = "200000 100000\n"}},
                        [] { EXPECT_EQ(System::availableCpuCount(), 2U); });
}

TEST(SystemCpuTests, IgnoresAQuotaLargerThanTheMachine)
{
    Tests::runOnMachine({{.path = "sys/devices/system/cpu/online", .text = "0\n"}, {.path = "sys/fs/cgroup/cpu.max", .text = "800000 100000\n"}}, [] {
        EXPECT_EQ(System::cpuCount(), 1U);
        EXPECT_EQ(System::availableCpuCount(), 1U);
    });
}

TEST(SystemCpuTests, RoundsTheQuotaUp)
{
    if (!hasTwoCpus())
        GTEST_SKIP() << "this process may use one CPU only";

    for (const std::string_view quota : {"100001 100000\n", "150000 100000\n", "200000 100000\n", "1500 1000\n"}) {
        SCOPED_TRACE(quota);
        Tests::runOnMachine({kManyCpus, {.path = "sys/fs/cgroup/cpu.max", .text = quota}}, [] { EXPECT_EQ(System::availableCpuCount(), 2U); });
    }
    for (const std::string_view quota : {"100000 100000\n", "50000 100000\n", "1000 1000000\n"}) {
        SCOPED_TRACE(quota);
        Tests::runOnMachine({kManyCpus, {.path = "sys/fs/cgroup/cpu.max", .text = quota}}, [] { EXPECT_EQ(System::availableCpuCount(), 1U); });
    }
}

TEST(SystemCpuTests, IgnoresAFileThatIsNotAQuota)
{
    if (!hasTwoCpus())
        GTEST_SKIP() << "this process may use one CPU only";

    for (const std::string_view text : {"max 100000\n", "", "abc\n", "100000\n", "100000 0\n", "-1 100000\n", "1 2 3\n", "99999999999999999999999 1\n"}) {
        SCOPED_TRACE(text);
        Tests::runOnMachine({kManyCpus, {.path = "sys/fs/cgroup/cpu.max", .text = text}}, [] { EXPECT_GE(System::availableCpuCount(), 2U); });
    }
}

TEST(SystemCpuTests, DoesNotReadACgroupV1)
{
    if (!hasTwoCpus())
        GTEST_SKIP() << "this process may use one CPU only";

    Tests::runOnMachine({kManyCpus,
                         {.path = "proc/self/cgroup", .text = "12:cpu,cpuacct:/docker/0123abcd\n1:name=systemd:/docker/0123abcd\n"},
                         {.path = "sys/fs/cgroup/docker/0123abcd/cpu.max", .text = "100000 100000\n"}},
                        [] { EXPECT_GE(System::availableCpuCount(), 2U); });
}

TEST(SystemCpuTests, CountsTheCoresByTheirSiblings)
{
    // Two cores of two threads, then a core alone.
    Tests::runOnMachine({{.path = "sys/devices/system/cpu/cpu0/topology/thread_siblings_list", .text = "0,2\n"},
                         {.path = "sys/devices/system/cpu/cpu1/topology/thread_siblings_list", .text = "1,3\n"},
                         {.path = "sys/devices/system/cpu/cpu2/topology/thread_siblings_list", .text = "0,2\n"},
                         {.path = "sys/devices/system/cpu/cpu3/topology/thread_siblings_list", .text = "1,3\n"},
                         {.path = "sys/devices/system/cpu/cpu4/topology/thread_siblings_list", .text = "4\n"},
                         {.path = "sys/devices/system/cpu/cpufreq/boost", .text = "1\n"}},
                        [] { EXPECT_EQ(System::physicalCoreCount(), 3U); });
}

TEST(SystemCpuTests, ReadsTheNameOfAnX86Processor)
{
    constexpr std::string_view kCpuInfo =
        "processor\t: 0\nmodel\t\t: 170\nmodel name\t: Intel(R) Core(TM) Ultra 9 185H\nstepping\t: 4\n\n"
        "processor\t: 1\nmodel name\t: Another name\n";

    Tests::runOnMachine({{.path = "proc/cpuinfo", .text = kCpuInfo}}, [] { EXPECT_EQ(System::cpuName(), "Intel(R) Core(TM) Ultra 9 185H"); });
}

TEST(SystemCpuTests, GivesNoNameForAnArmProcessorWithoutOne)
{
    constexpr std::string_view kCpuInfo = "processor\t: 0\nCPU implementer\t: 0x41\n\nModel\t\t: Raspberry Pi 4 Model B Rev 1.1\n";

    for (const std::string_view text : {kCpuInfo, std::string_view("model name\t: \n")}) {
        SCOPED_TRACE(text);
        Tests::runOnMachine({{.path = "proc/cpuinfo", .text = text}}, [] { EXPECT_EQ(System::cpuName(), std::nullopt); });
    }
}

TEST(SystemCpuTests, KnowsNothingWithoutProcAndSys)
{
    Tests::runOnMachine({}, [] {
        EXPECT_GE(System::cpuCount(), 1U);
        EXPECT_GE(System::availableCpuCount(), 1U);
        EXPECT_EQ(System::physicalCoreCount(), std::nullopt);
        EXPECT_EQ(System::cpuName(), std::nullopt);
    });
}

#endif
