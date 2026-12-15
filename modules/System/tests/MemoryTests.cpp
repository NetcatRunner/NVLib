#include <NVLib/System/Memory.hpp>

#include <gtest/gtest.h>

#include <bit>
#include <cstddef>

#if defined(__linux__)
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <sched.h>
#include <stdlib.h>   // NOLINT(modernize-deprecated-headers): mkdtemp() is POSIX, in <stdlib.h> only
#include <unistd.h>
#endif

namespace System = NVLib::System;

// ── totalMemory(), availableMemory(), processMemory() and pageSize() ────────────────────────────

TEST(SystemMemoryTests, GivesAPageSizeThatIsAPowerOfTwo)
{
    constexpr std::size_t kSmallestPage = 4096;

    EXPECT_GE(System::pageSize(), kSmallestPage);
    EXPECT_TRUE(std::has_single_bit(System::pageSize()));
}

#if defined(__linux__)

TEST(SystemMemoryTests, GivesTheMemoryOfTheMachine)
{
    const std::uint64_t available = System::availableMemory().value_or(0);

    EXPECT_GT(available, 0U);
    EXPECT_LE(available, System::totalMemory().value_or(0));
}

TEST(SystemMemoryTests, GivesTheMemoryOfTheProcess)
{
    const auto memory = System::processMemory().value_or(System::ProcessMemory{});

    EXPECT_GT(memory.resident, 0U);
    EXPECT_LE(memory.resident, memory.peakResident);
}

TEST(SystemMemoryTests, FollowsTheMemoryThatTheProcessWrites)
{
    constexpr std::size_t kWritten = 1 << 26;   // 64 MiB
    constexpr std::uint64_t kSeen = kWritten / 2;

    const auto before = System::processMemory().value_or(System::ProcessMemory{});
    const std::vector<unsigned char> bytes(kWritten, 1);
    const auto after = System::processMemory().value_or(System::ProcessMemory{});

    EXPECT_GE(after.resident, before.resident + kSeen);
    EXPECT_GE(after.peakResident, before.peakResident + kSeen);
    EXPECT_EQ(std::accumulate(bytes.begin(), bytes.end(), std::size_t{0}), kWritten);   // the bytes are used: they are written
}

// ── Other machines ──────────────────────────────────────────────────────────────────────────────

namespace {

    struct File final {
        std::string_view path;
        std::string_view text;
    };

    /// Expects `check` to be `true` on a machine that has only these `files`: a process whose root folder is a temporary
    /// one. Skips the test when the system refuses it.
    void expectOnMachine(std::initializer_list<File> files, bool (*check)())
    {
        constexpr int kRefused = 2;

        std::string name = (std::filesystem::temp_directory_path() / "nvlib-memory-XXXXXX").string();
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

}

TEST(SystemMemoryTests, ConvertsTheKilobytesToBytes)
{
    expectOnMachine({{.path = "proc/meminfo", .text = "MemTotal:       16318412 kB\nMemFree:          204800 kB\nMemAvailable:    8159206 kB\n"},
                     {.path = "proc/self/status", .text = "Name:\tapp\nVmHWM:\t    2048 kB\nVmRSS:\t    1024 kB\n"}},
                    [] {
                        constexpr std::uint64_t kTotal = 16'710'053'888;
                        constexpr std::uint64_t kAvailable = kTotal / 2;
                        constexpr std::uint64_t kResident = 1'048'576;
                        const auto process = System::processMemory();
                        return System::totalMemory() == kTotal && System::availableMemory() == kAvailable && process
                            && process->resident == kResident && process->peakResident == 2 * kResident;
                    });
}

TEST(SystemMemoryTests, GivesNothingForAMissingLine)
{
    expectOnMachine({{.path = "proc/meminfo", .text = "MemTotal: 1 kB\nMemFree: 1 kB\n"},   // Linux before 3.14
                     {.path = "proc/self/status", .text = "Name:\tapp\nVmRSS:\t1 kB\n"}},
                    [] { return System::totalMemory() && !System::availableMemory() && !System::processMemory(); });
}

TEST(SystemMemoryTests, GivesNothingForAnInvalidLine)
{
    for (const std::string_view line : {"MemTotal:\n", "MemTotal: kB\n", "MemTotal: 12\n", "MemTotal: 12 MB\n", "MemTotal: abc kB\n", "MemTotal: -1 kB\n",
                                        "MemTotal: 1 2 kB\n", "MemTotal 12 kB\n", "MemTotals: 12 kB\n", "MemTotal: 18014398509481984 kB\n"})
        expectOnMachine({{.path = "proc/meminfo", .text = line}}, [] { return !System::totalMemory(); });
}

TEST(SystemMemoryTests, ReadsTheLargestValue)
{
    expectOnMachine({{.path = "proc/meminfo", .text = "MemTotal: 18014398509481983 kB"}}, [] {   // 2^64 - 1024 bytes, without a final newline
        constexpr std::uint64_t kLargest = 18'446'744'073'709'550'592U;
        return System::totalMemory() == kLargest;
    });
}

TEST(SystemMemoryTests, KnowsNothingWithoutProc)
{
    expectOnMachine({}, [] { return !System::totalMemory() && !System::availableMemory() && !System::processMemory() && System::pageSize() > 0; });
}

#endif
