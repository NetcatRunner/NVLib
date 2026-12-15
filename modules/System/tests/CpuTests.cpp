#include <NVLib/System/Cpu.hpp>

#include <NVLib/String/Trim.hpp>
#include <NVLib/System/Platform.hpp>

#include <gtest/gtest.h>

#if defined(__linux__)
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>

#include <sched.h>
#include <stdlib.h>   // NOLINT(modernize-deprecated-headers): mkdtemp() is POSIX, in <stdlib.h> only
#include <unistd.h>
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

    struct File final {
        std::string_view path;
        std::string_view text;
    };

    constexpr File kManyCpus = {.path = "sys/devices/system/cpu/online", .text = "0-63\n"};

    /// Expects `check` to be `true` on a machine that has only these `files`: a process whose root folder is a temporary
    /// one. Skips the test when the system refuses it.
    void expectOnMachine(std::initializer_list<File> files, bool (*check)())
    {
        constexpr int kRefused = 2;

        std::string name = (std::filesystem::temp_directory_path() / "nvlib-cpu-XXXXXX").string();
        ASSERT_NE(::mkdtemp(name.data()), nullptr);
        const std::filesystem::path root = name;
        for (const File& file : files) {
            std::filesystem::create_directories((root / file.path).parent_path());
            std::ofstream(root / file.path) << file.text;
        }

        const auto run = [&root, check] {
            // chroot() needs to be root, or a new user namespace.
            if (::unshare(CLONE_NEWUSER) == -1 || ::chroot(root.c_str()) == -1 || ::chdir("/") == -1)
                std::_Exit(kRefused);
            std::_Exit(check() ? EXIT_SUCCESS : EXIT_FAILURE);
        };
        bool refused = false;
        const auto succeeds = [&refused](int status) {
            refused = testing::ExitedWithCode(kRefused)(status);
            return refused || testing::ExitedWithCode(EXIT_SUCCESS)(status);
        };
        EXPECT_EXIT(run(), succeeds, "");
        std::filesystem::remove_all(root);
        if (refused)
            GTEST_SKIP() << "this user may not change its root folder here";
    }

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

    expectOnMachine({kManyCpus,
                     {.path = "proc/self/cgroup", .text = "0::/app.slice/worker.service\n"},
                     {.path = "sys/fs/cgroup/app.slice/cpu.max", .text = "150000 100000\n"},
                     {.path = "sys/fs/cgroup/app.slice/worker.service/cpu.max", .text = "max 100000\n"}},
                    [] { return System::cpuCount() > 2 && System::availableCpuCount() == 2; });
}

TEST(SystemCpuTests, FollowsTheQuotaOfAContainer)
{
    if (!hasTwoCpus())
        GTEST_SKIP() << "this process may use one CPU only";

    // The path is the one of the host, not mounted in the container.
    expectOnMachine({kManyCpus,
                     {.path = "proc/self/cgroup", .text = "0::/docker/0123abcd\n"},
                     {.path = "sys/fs/cgroup/cpu.max", .text = "200000 100000\n"}},
                    [] { return System::availableCpuCount() == 2; });
}

TEST(SystemCpuTests, IgnoresAQuotaLargerThanTheMachine)
{
    expectOnMachine({{.path = "sys/devices/system/cpu/online", .text = "0\n"},
                     {.path = "sys/fs/cgroup/cpu.max", .text = "800000 100000\n"}},
                    [] { return System::cpuCount() == 1 && System::availableCpuCount() == 1; });
}

TEST(SystemCpuTests, RoundsTheQuotaUp)
{
    if (!hasTwoCpus())
        GTEST_SKIP() << "this process may use one CPU only";

    for (const std::string_view quota : {"100001 100000\n", "150000 100000\n", "200000 100000\n", "1500 1000\n"})
        expectOnMachine({kManyCpus, {.path = "sys/fs/cgroup/cpu.max", .text = quota}}, [] { return System::availableCpuCount() == 2; });

    for (const std::string_view quota : {"100000 100000\n", "50000 100000\n", "1000 1000000\n"})
        expectOnMachine({kManyCpus, {.path = "sys/fs/cgroup/cpu.max", .text = quota}}, [] { return System::availableCpuCount() == 1; });
}

TEST(SystemCpuTests, IgnoresAFileThatIsNotAQuota)
{
    if (!hasTwoCpus())
        GTEST_SKIP() << "this process may use one CPU only";

    for (const std::string_view text : {"max 100000\n", "", "abc\n", "100000\n", "100000 0\n", "-1 100000\n", "1 2 3\n", "99999999999999999999999 1\n"})
        expectOnMachine({kManyCpus, {.path = "sys/fs/cgroup/cpu.max", .text = text}}, [] { return System::availableCpuCount() >= 2; });
}

TEST(SystemCpuTests, DoesNotReadACgroupV1)
{
    if (!hasTwoCpus())
        GTEST_SKIP() << "this process may use one CPU only";

    expectOnMachine({kManyCpus,
                     {.path = "proc/self/cgroup", .text = "12:cpu,cpuacct:/docker/0123abcd\n1:name=systemd:/docker/0123abcd\n"},
                     {.path = "sys/fs/cgroup/docker/0123abcd/cpu.max", .text = "100000 100000\n"}},
                    [] { return System::availableCpuCount() >= 2; });
}

TEST(SystemCpuTests, CountsTheCoresByTheirSiblings)
{
    // Two cores of two threads, then a core alone.
    expectOnMachine({{.path = "sys/devices/system/cpu/cpu0/topology/thread_siblings_list", .text = "0,2\n"},
                     {.path = "sys/devices/system/cpu/cpu1/topology/thread_siblings_list", .text = "1,3\n"},
                     {.path = "sys/devices/system/cpu/cpu2/topology/thread_siblings_list", .text = "0,2\n"},
                     {.path = "sys/devices/system/cpu/cpu3/topology/thread_siblings_list", .text = "1,3\n"},
                     {.path = "sys/devices/system/cpu/cpu4/topology/thread_siblings_list", .text = "4\n"},
                     {.path = "sys/devices/system/cpu/cpufreq/boost", .text = "1\n"}},
                    [] { return System::physicalCoreCount() == 3; });
}

TEST(SystemCpuTests, ReadsTheNameOfAnX86Processor)
{
    constexpr std::string_view kCpuInfo =
        "processor\t: 0\nmodel\t\t: 170\nmodel name\t: Intel(R) Core(TM) Ultra 9 185H\nstepping\t: 4\n\n"
        "processor\t: 1\nmodel name\t: Another name\n";

    expectOnMachine({{.path = "proc/cpuinfo", .text = kCpuInfo}}, [] { return System::cpuName() == "Intel(R) Core(TM) Ultra 9 185H"; });
}

TEST(SystemCpuTests, GivesNoNameForAnArmProcessorWithoutOne)
{
    constexpr std::string_view kCpuInfo = "processor\t: 0\nCPU implementer\t: 0x41\n\nModel\t\t: Raspberry Pi 4 Model B Rev 1.1\n";

    for (const std::string_view text : {kCpuInfo, std::string_view("model name\t: \n")})
        expectOnMachine({{.path = "proc/cpuinfo", .text = text}}, [] { return System::cpuName() == std::nullopt; });
}

TEST(SystemCpuTests, KnowsNothingWithoutProcAndSys)
{
    expectOnMachine({}, [] {
        return System::cpuCount() >= 1 && System::availableCpuCount() >= 1 && System::physicalCoreCount() == std::nullopt
            && System::cpuName() == std::nullopt;
    });
}

#endif
