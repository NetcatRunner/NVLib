#include <NVLib/Hash/Crc32.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <print>
#include <ratio>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Hash = NVLib::Hash;

namespace {

    // The check values of the two checksums, published with their polynomials.
    constexpr std::string_view kDigits = "123456789";
    constexpr std::uint32_t kDigitsCrc32 = 0xcbf43926;
    constexpr std::uint32_t kDigitsCrc32c = 0xe3069283;

    // CRC-32D, for another polynomial than the two of NVLib: 0xA833982B, in reversed bit order.
    constexpr std::uint32_t kCrc32dPolynomial = 0xd419cc15;
    constexpr std::uint32_t kDigitsCrc32d = 0x87315576;

    /// Data and its two checksums, computed without NVLib: by zlib, and by the CRC-32C instruction of the processor.
    struct Reference final {
        std::string_view data;
        std::uint32_t crc32 = 0;
        std::uint32_t crc32c = 0;
    };

    constexpr std::array kReferences = {
        Reference{.data = "", .crc32 = 0, .crc32c = 0},
        Reference{.data = "a", .crc32 = 0xe8b7be43, .crc32c = 0xc1d04330},
        Reference{.data = kDigits, .crc32 = kDigitsCrc32, .crc32c = kDigitsCrc32c},
        Reference{.data = "The quick brown fox jumps over the lazy dog", .crc32 = 0x414fa339, .crc32c = 0x22620404},
        Reference{.data = "IEND", .crc32 = 0xae426082, .crc32c = 0xb917b5ee},   // the end of every PNG file
        Reference{.data = {"\xFF\0\0\x01", 4}, .crc32 = 0x8846e97b, .crc32c = 0x920f2086},
        Reference{.data = {"a\0b", 3}, .crc32 = 0x15e87871, .crc32c = 0x63f9a95c},
        Reference{.data = "caf\xC3\xA9", .crc32 = 0x98ad42b5, .crc32c = 0x9d248f38},   // UTF-8
    };

    /// `Size` bytes, the first one `first` and each next one `step` further.
    template <std::size_t Size>
    constexpr std::array<std::byte, Size> sequence(std::uint8_t first, int step)
    {
        std::array<std::byte, Size> bytes{};
        std::ranges::generate(bytes, [value = int{first}, step]() mutable {
            const auto byte = static_cast<std::byte>(value);
            value += step;
            return byte;
        });
        return bytes;
    }

    constexpr std::array kBlock = sequence<64>(0, 1);
    constexpr std::uint32_t kBlockCrc32 = 0x100ece8c;
    constexpr std::uint32_t kBlockCrc32c = 0xfb6d36eb;

    /// Whether `Checksum` gives `expected` for `data`, cut in two at every position.
    template <typename Checksum, typename Data>
    constexpr bool givesTheSameValueForAnyCut(Data data, std::uint32_t expected)
    {
        for (std::size_t cut = 0; cut <= data.size(); ++cut) {
            const auto middle = std::next(data.begin(), static_cast<std::ptrdiff_t>(cut));
            if (Checksum().update(Data(data.begin(), middle)).update(Data(middle, data.end())).value() != expected)
                return false;
        }
        return true;
    }

}

// ── Compile time: the checksums are constexpr ───────────────────────────────────────────────────

static_assert(Hash::crc32(kDigits) == kDigitsCrc32);
static_assert(Hash::crc32c(kDigits) == kDigitsCrc32c);
static_assert(Hash::crc32("") == 0);
static_assert(Hash::crc32c("") == 0);
static_assert(std::ranges::all_of(kReferences, [](const Reference& reference) {
    return Hash::crc32(reference.data) == reference.crc32 && Hash::crc32c(reference.data) == reference.crc32c;
}));

static_assert(Hash::crc32(kBlock) == kBlockCrc32);
static_assert(Hash::crc32c(kBlock) == kBlockCrc32c);
static_assert(givesTheSameValueForAnyCut<Hash::Crc32>(std::span<const std::byte>(kBlock), kBlockCrc32));
static_assert(givesTheSameValueForAnyCut<Hash::Crc32c>(std::span<const std::byte>(kBlock), kBlockCrc32c));

static_assert(Hash::BasicCrc32<kCrc32dPolynomial>().update(kDigits).value() == kDigitsCrc32d);

// ── crc32() and crc32c() ────────────────────────────────────────────────────────────────────────

TEST(HashCrc32Tests, MatchesTheReferenceValues)
{
    for (const Reference& reference : kReferences) {
        const std::string text(reference.data);
        EXPECT_EQ(Hash::crc32(text), reference.crc32) << testing::PrintToString(text);
        EXPECT_EQ(Hash::crc32c(text), reference.crc32c) << testing::PrintToString(text);
    }
}

TEST(HashCrc32Tests, ReadsBytesAsTheTextOfTheSameContent)
{
    for (const Reference& reference : kReferences) {
        const std::span<const std::byte> bytes = std::as_bytes(std::span(reference.data));
        EXPECT_EQ(Hash::crc32(bytes), reference.crc32) << testing::PrintToString(reference.data);
        EXPECT_EQ(Hash::crc32c(bytes), reference.crc32c) << testing::PrintToString(reference.data);
    }
}

TEST(HashCrc32Tests, MatchesTheExamplesOfRfc3720)
{
    constexpr std::size_t kSize = 32;
    constexpr std::uint8_t kLast = kSize - 1;

    EXPECT_EQ(Hash::crc32c(sequence<kSize>(0, 0)), 0x8a9136aa);
    EXPECT_EQ(Hash::crc32c(sequence<kSize>(0xFF, 0)), 0x62a8ab43);
    EXPECT_EQ(Hash::crc32c(sequence<kSize>(0, 1)), 0x46dd794e);
    EXPECT_EQ(Hash::crc32c(sequence<kSize>(kLast, -1)), 0x113fdb5c);
}

TEST(HashCrc32Tests, ReadsAnyContiguousBytes)
{
    std::vector<std::byte> bytes(kBlock.begin(), kBlock.end());
    EXPECT_EQ(Hash::crc32(bytes), kBlockCrc32);
    EXPECT_EQ(Hash::crc32(std::span(bytes)), kBlockCrc32);   // of mutable bytes
    EXPECT_EQ(Hash::crc32(std::vector<std::byte>()), 0U);
    EXPECT_EQ(Hash::crc32c(bytes), kBlockCrc32c);
    EXPECT_EQ(Hash::crc32c(std::vector<std::byte>()), 0U);
}

TEST(HashCrc32Tests, DetectsEveryFlippedBit)
{
    constexpr std::size_t kByteBits = 8;

    for (std::size_t bit = 0; bit < kBlock.size() * kByteBits; ++bit) {
        std::array block = kBlock;
        block[bit / kByteBits] ^= std::byte{1} << (bit % kByteBits);
        EXPECT_NE(Hash::crc32(block), kBlockCrc32) << "bit " << bit;
        EXPECT_NE(Hash::crc32c(block), kBlockCrc32c) << "bit " << bit;
    }
}

TEST(HashCrc32Tests, DetectsMissingOrAddedZeros)
{
    for (std::size_t size = 0; size < kBlock.size(); ++size) {
        EXPECT_NE(Hash::crc32(std::string(size, '\0')), Hash::crc32(std::string(size + 1, '\0'))) << size << " zeros";
        EXPECT_NE(Hash::crc32c(std::string(size, '\0')), Hash::crc32c(std::string(size + 1, '\0'))) << size << " zeros";
    }
}

// ── Crc32 and Crc32c ────────────────────────────────────────────────────────────────────────────

TEST(HashCrc32Tests, GivesTheChecksumOfTheWholeForAnyCut)
{
    const std::string text(kBlock.size(), 'x');
    EXPECT_TRUE(givesTheSameValueForAnyCut<Hash::Crc32>(std::string_view(text), Hash::crc32(text)));
    EXPECT_TRUE(givesTheSameValueForAnyCut<Hash::Crc32c>(std::string_view(text), Hash::crc32c(text)));
    EXPECT_TRUE(givesTheSameValueForAnyCut<Hash::Crc32>(std::span<const std::byte>(kBlock), kBlockCrc32));
    EXPECT_TRUE(givesTheSameValueForAnyCut<Hash::Crc32c>(std::span<const std::byte>(kBlock), kBlockCrc32c));
}

TEST(HashCrc32Tests, MixesTextAndBytes)
{
    const std::string digits(kDigits);
    const std::span<const std::byte> bytes = std::as_bytes(std::span(digits));
    EXPECT_EQ(Hash::Crc32().update("1234").update(bytes.subspan<4>()).value(), kDigitsCrc32);
    EXPECT_EQ(Hash::Crc32c().update(bytes.first<4>()).update("56789").value(), kDigitsCrc32c);
}

TEST(HashCrc32Tests, GivesItsValueAtAnyTime)
{
    Hash::Crc32 checksum;
    EXPECT_EQ(checksum.value(), 0U);
    EXPECT_EQ(checksum.update("a").value(), Hash::crc32("a"));
    EXPECT_EQ(checksum.value(), Hash::crc32("a"));
    EXPECT_EQ(checksum.update("").update(std::span<const std::byte>()).value(), Hash::crc32("a"));   // nothing to add
    EXPECT_EQ(checksum.update("b").value(), Hash::crc32("ab"));
}

TEST(HashCrc32Tests, ChainsTheUpdatesOfOneObject)
{
    Hash::Crc32 checksum;
    EXPECT_EQ(&checksum.update("a"), &checksum);
    EXPECT_EQ(&checksum.update(kBlock), &checksum);
}

TEST(HashCrc32Tests, ContinuesACopyOnItsOwn)
{
    Hash::Crc32 header;
    header.update("header");

    Hash::Crc32 first = header;
    Hash::Crc32 second = header;
    EXPECT_EQ(first.update("first").value(), Hash::crc32("headerfirst"));
    EXPECT_EQ(second.update("second").value(), Hash::crc32("headersecond"));
    EXPECT_EQ(header.value(), Hash::crc32("header"));
}

TEST(HashCrc32Tests, ReadsALongDataInBlocks)
{
    constexpr std::size_t kSize = 100'000;
    constexpr std::size_t kBlockSize = 4096;

    std::string data(kSize, '\0');
    std::ranges::generate(data, [value = 0U]() mutable { return static_cast<char>(value++); });   // every byte, 0x80 to 0xFF included

    Hash::Crc32 crc32;
    Hash::Crc32c crc32c;
    for (std::size_t offset = 0; offset < data.size(); offset += kBlockSize) {
        const std::string_view block = std::string_view(data).substr(offset, kBlockSize);
        crc32.update(block);
        crc32c.update(block);
    }
    EXPECT_EQ(crc32.value(), 0xaacf4fc9);   // the values of zlib and of the processor
    EXPECT_EQ(crc32c.value(), 0xec719d7d);
}

// ── Speed ───────────────────────────────────────────────────────────────────────────────────────

namespace {

    /// The milliseconds of one `checksum` of `data`, the best of several runs.
    double milliseconds(std::string_view data, const std::function<std::uint32_t(std::string_view)>& checksum)
    {
        constexpr int kRuns = 10;

        auto best = std::chrono::duration<double, std::milli>::max();
        for (int run = 0; run < kRuns; ++run) {
            const auto start = std::chrono::steady_clock::now();
            EXPECT_NE(checksum(data), 0U);   // the checksum is used: it is computed
            best = std::min<std::chrono::duration<double, std::milli>>(best, std::chrono::steady_clock::now() - start);
        }
        return best.count();
    }

}

// build/release/bin/NVLibHashTests --gtest_also_run_disabled_tests --gtest_filter='HashCrc32Tests.DISABLED_*'
TEST(HashCrc32Tests, DISABLED_MeasuresItsSpeed)
{
    constexpr std::size_t kMebibytes = 16;
    const std::string data(kMebibytes << 20, 'x');

    std::println("{} MiB: crc32 {:.1f} ms, crc32c {:.1f} ms", kMebibytes, milliseconds(data, [](std::string_view str) { return Hash::crc32(str); }),
                 milliseconds(data, [](std::string_view str) { return Hash::crc32c(str); }));
}
