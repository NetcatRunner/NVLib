#include <NVLib/System/Memory.hpp>

#include <gtest/gtest.h>

#include <bit>
#include <cstddef>

#if defined(__linux__)
#include "Support.hpp"

#include <cstdint>
#include <numeric>
#include <optional>
#include <string_view>
#include <vector>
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

namespace Tests = NVLib::System::Tests;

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

TEST(SystemMemoryTests, ConvertsTheKilobytesToBytes)
{
    Tests::runOnMachine({{.path = "proc/meminfo", .text = "MemTotal:       16318412 kB\nMemFree:          204800 kB\nMemAvailable:    8159206 kB\n"},
                         {.path = "proc/self/status", .text = "Name:\tapp\nVmHWM:\t    2048 kB\nVmRSS:\t    1024 kB\n"}},
                        [] {
                            constexpr std::uint64_t kTotal = 16'710'053'888;
                            constexpr std::uint64_t kAvailable = kTotal / 2;
                            constexpr std::uint64_t kResident = 1'048'576;
                            const auto process = System::processMemory().value_or(System::ProcessMemory{});
                            EXPECT_EQ(System::totalMemory(), kTotal);
                            EXPECT_EQ(System::availableMemory(), kAvailable);
                            EXPECT_EQ(process.resident, kResident);
                            EXPECT_EQ(process.peakResident, 2 * kResident);
                        });
}

TEST(SystemMemoryTests, GivesNothingForAMissingLine)
{
    Tests::runOnMachine({{.path = "proc/meminfo", .text = "MemTotal: 1 kB\nMemFree: 1 kB\n"},   // Linux before 3.14
                         {.path = "proc/self/status", .text = "Name:\tapp\nVmRSS:\t1 kB\n"}},
                        [] {
                            EXPECT_TRUE(System::totalMemory());
                            EXPECT_EQ(System::availableMemory(), std::nullopt);
                            EXPECT_FALSE(System::processMemory());
                        });
}

TEST(SystemMemoryTests, GivesNothingForAnInvalidLine)
{
    for (const std::string_view line : {"MemTotal:\n", "MemTotal: kB\n", "MemTotal: 12\n", "MemTotal: 12 MB\n", "MemTotal: abc kB\n", "MemTotal: -1 kB\n",
                                        "MemTotal: 1 2 kB\n", "MemTotal: 1 kB 2\n", "MemTotal 12 kB\n", "MemTotals: 12 kB\n",
                                        "MemTotal: 18014398509481984 kB\n"}) {
        SCOPED_TRACE(line);
        Tests::runOnMachine({{.path = "proc/meminfo", .text = line}}, [] { EXPECT_EQ(System::totalMemory(), std::nullopt); });
    }
}

TEST(SystemMemoryTests, ReadsTheLargestValue)
{
    // 2^64 - 1024 bytes, without a final newline.
    Tests::runOnMachine({{.path = "proc/meminfo", .text = "MemTotal: 18014398509481983 kB"}}, [] {
        constexpr std::uint64_t kLargest = 18'446'744'073'709'550'592U;
        EXPECT_EQ(System::totalMemory(), kLargest);
    });
}

TEST(SystemMemoryTests, KnowsNothingWithoutProc)
{
    Tests::runOnMachine({}, [] {
        EXPECT_EQ(System::totalMemory(), std::nullopt);
        EXPECT_EQ(System::availableMemory(), std::nullopt);
        EXPECT_FALSE(System::processMemory());
        EXPECT_GT(System::pageSize(), 0U);
    });
}

#endif
