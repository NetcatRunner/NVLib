#include <NVLib/Encoding/HexDump.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <new>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Encoding = NVLib::Encoding;

namespace {

    // The death test needs assert(); without it, 0 byte per line is 1.
#ifdef NDEBUG
    constexpr bool kAssertsEnabled = false;
#else
    constexpr bool kAssertsEnabled = true;
#endif

    // AddressSanitizer stops the program on an impossible size, before std::bad_alloc.
#ifdef __SANITIZE_ADDRESS__
    constexpr bool kAddressSanitizer = true;
#else
    constexpr bool kAddressSanitizer = false;
#endif

    constexpr std::string_view kRequest = "GET / HTTP/1.1\r\nHost: a.b\r\n\r\n";   // 29 bytes
    constexpr std::string_view kFirstLine = "00000000  47 45 54 20 2f 20 48 54  54 50 2f 31 2e 31 0d 0a  |GET / HTTP/1.1..|\n";

    constexpr std::size_t kNoLimit = std::numeric_limits<std::size_t>::max();

    /// The bytes of `text`, one per character.
    std::vector<std::byte> bytesOf(std::string_view text)
    {
        std::vector<std::byte> bytes;
        bytes.reserve(text.size());
        for (const char character : text)
            bytes.push_back(static_cast<std::byte>(character));
        return bytes;
    }

    /// The last line of `dump`, without its `\n`.
    std::string_view lastLine(std::string_view dump)
    {
        dump.remove_suffix(1);
        return dump.substr(dump.rfind('\n') + 1);   // npos + 1 is 0: a single line
    }

}

// ── The lines ────────────────────────────────────────────────────────────────────────────────────────────────────────

static_assert(Encoding::hexDump("GET / HTTP/1.1\r\n") == kFirstLine);
static_assert(Encoding::hexDump("").empty());
static_assert(Encoding::hexDump(std::span<const std::byte>()).empty());
static_assert(Encoding::hexDump("GET", {.maxBytes = 1}) == "00000000  47                                                |G|\n... 2 more bytes\n");

// The expected lines of these two tests are the output of `hexdump -C`.
TEST(EncodingHexDumpTests, ShowsTheLayoutOfHexdump)
{
    EXPECT_EQ(Encoding::hexDump(kRequest), "00000000  47 45 54 20 2f 20 48 54  54 50 2f 31 2e 31 0d 0a  |GET / HTTP/1.1..|\n"
                                           "00000010  48 6f 73 74 3a 20 61 2e  62 0d 0a 0d 0a           |Host: a.b....|\n");
}

TEST(EncodingHexDumpTests, PadsTheLastLine)
{
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 1)), "00000000  47                                                |G|\n");
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 8)), "00000000  47 45 54 20 2f 20 48 54                           |GET / HT|\n");
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 9)), "00000000  47 45 54 20 2f 20 48 54  54                       |GET / HTT|\n");
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 15)), "00000000  47 45 54 20 2f 20 48 54  54 50 2f 31 2e 31 0d     |GET / HTTP/1.1.|\n");
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 16)), kFirstLine);
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 17)), std::string(kFirstLine) + "00000010  48                                                |H|\n");
}

TEST(EncodingHexDumpTests, KeepsTheTextInItsColumnForEveryLength)
{
    const std::size_t column = kFirstLine.find('|');

    for (std::size_t length = 1; length <= kRequest.size(); ++length)
        EXPECT_EQ(lastLine(Encoding::hexDump(kRequest.substr(0, length))).find('|'), column) << length;
}

TEST(EncodingHexDumpTests, ShowsADotForAByteThatIsNotPrintable)
{
    EXPECT_EQ(Encoding::hexDump(std::string_view("\x00\x7f\x80\xff", 4)), "00000000  00 7f 80 ff                                       |....|\n");
    EXPECT_EQ(Encoding::hexDump("\x1f ~|"), "00000000  1f 20 7e 7c                                       |. ~||\n");   // both ends, and a bar

    constexpr int kByteValues = 256;
    for (int value = 0; value < kByteValues; ++value) {
        const char character = static_cast<char>(value);
        const char shown = value >= 0x20 && value < 0x7F ? character : '.';
        EXPECT_TRUE(Encoding::hexDump(std::string_view(&character, 1)).ends_with(std::string("  |") + shown + "|\n")) << value;
    }
}

TEST(EncodingHexDumpTests, WritesRepeatedLines)
{
    EXPECT_EQ(Encoding::hexDump(std::string(48, 'A')), "00000000  41 41 41 41 41 41 41 41  41 41 41 41 41 41 41 41  |AAAAAAAAAAAAAAAA|\n"
                                                      "00000010  41 41 41 41 41 41 41 41  41 41 41 41 41 41 41 41  |AAAAAAAAAAAAAAAA|\n"
                                                      "00000020  41 41 41 41 41 41 41 41  41 41 41 41 41 41 41 41  |AAAAAAAAAAAAAAAA|\n");
}

TEST(EncodingHexDumpTests, GivesTheSameTextForTextAndBytes)
{
    constexpr std::string_view kText("caf\xC3\xA9\0!", 7);   // UTF-8 and a '\0'

    EXPECT_EQ(Encoding::hexDump(kText), Encoding::hexDump(bytesOf(kText)));
    EXPECT_EQ(Encoding::hexDump(kText, {.bytesPerLine = 4, .maxBytes = 6}), Encoding::hexDump(bytesOf(kText), {.bytesPerLine = 4, .maxBytes = 6}));
}

// ── bytesPerLine ─────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(EncodingHexDumpTests, PutsTheGapInTheMiddleOfTheLine)
{
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 12), {.bytesPerLine = 8}), "00000000  47 45 54 20  2f 20 48 54  |GET / HT|\n"
                                                                              "00000008  54 50 2f 31               |TP/1|\n");
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 7), {.bytesPerLine = 5}), "00000000  47 45 54  20 2f  |GET /|\n"   // the first half is the longer one
                                                                             "00000005  20 48            | H|\n");
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 3), {.bytesPerLine = 2}), "00000000  47  45  |GE|\n"
                                                                             "00000002  54      |T|\n");
    EXPECT_EQ(Encoding::hexDump(kRequest, {.bytesPerLine = 32}),
              "00000000  47 45 54 20 2f 20 48 54 54 50 2f 31 2e 31 0d 0a  48 6f 73 74 3a 20 61 2e 62 0d 0a 0d 0a           |GET / HTTP/1.1..Host: a.b....|\n");
}

TEST(EncodingHexDumpTests, WritesOneBytePerLine)
{
    EXPECT_EQ(Encoding::hexDump("GET", {.bytesPerLine = 1}), "00000000  47   |G|\n"
                                                             "00000001  45   |E|\n"
                                                             "00000002  54   |T|\n");
}

TEST(EncodingHexDumpTests, ZeroBytesPerLineIsAnAssert)
{
    if (!kAssertsEnabled)
        GTEST_SKIP() << "assert() is disabled in this build";
    EXPECT_DEATH(static_cast<void>(Encoding::hexDump(kRequest, {.bytesPerLine = 0})), "bytesPerLine is 0");
}

TEST(EncodingHexDumpTests, WithoutAssertsZeroBytesPerLineIsOne)
{
    if (kAssertsEnabled)
        GTEST_SKIP() << "assert() is enabled in this build";
    EXPECT_EQ(Encoding::hexDump(kRequest, {.bytesPerLine = 0}), Encoding::hexDump(kRequest, {.bytesPerLine = 1}));
}

TEST(EncodingHexDumpTests, ALineBeyondMemoryIsStdBadAlloc)
{
    if (kAddressSanitizer)
        GTEST_SKIP() << "AddressSanitizer stops the program instead of throwing std::bad_alloc";
    for (const std::size_t bytesPerLine : {kNoLimit, (kNoLimit / 3) + 1, (kNoLimit / 4) + 1})   // whose size would wrap around
        EXPECT_THROW(static_cast<void>(Encoding::hexDump("GET", {.bytesPerLine = bytesPerLine})), std::bad_alloc) << bytesPerLine;
}

// ── firstOffset ──────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(EncodingHexDumpTests, CountsFromTheFirstOffset)
{
    EXPECT_EQ(Encoding::hexDump(kRequest, {.firstOffset = 0x100}), "00000100  47 45 54 20 2f 20 48 54  54 50 2f 31 2e 31 0d 0a  |GET / HTTP/1.1..|\n"
                                                                   "00000110  48 6f 73 74 3a 20 61 2e  62 0d 0a 0d 0a           |Host: a.b....|\n");
    EXPECT_TRUE(Encoding::hexDump(kRequest, {.firstOffset = 0x89ABCDEF}).starts_with("89abcdef  47 "));   // not a multiple of 16
}

TEST(EncodingHexDumpTests, WidensTheOffsetsBeyond4GiB)
{
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 1), {.bytesPerLine = 2, .firstOffset = 0x1'0000'0000}), "100000000  47      |G|\n");
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 1), {.bytesPerLine = 2, .firstOffset = kNoLimit}), "ffffffffffffffff  47      |G|\n");
}

TEST(EncodingHexDumpTests, KeepsTheColumnsOfADumpThatCrosses4GiB)
{
    // The first offset takes the digits of the last one.
    EXPECT_EQ(Encoding::hexDump("GET", {.bytesPerLine = 2, .firstOffset = 0xFFFF'FFFE}), "0fffffffe  47  45  |GE|\n"
                                                                                         "100000000  54      |T|\n");
    // The last line starts below 4 GiB: 8 digits.
    EXPECT_EQ(Encoding::hexDump("GE", {.bytesPerLine = 2, .firstOffset = 0xFFFF'FFFE}), "fffffffe  47  45  |GE|\n");
    // Beyond the largest offset, back to 0.
    EXPECT_EQ(Encoding::hexDump("GET", {.bytesPerLine = 2, .firstOffset = kNoLimit - 1}), "fffffffffffffffe  47  45  |GE|\n"
                                                                                          "0000000000000000  54      |T|\n");
}

// ── maxBytes ─────────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(EncodingHexDumpTests, StopsAfterMaxBytes)
{
    const std::string_view line = kRequest.substr(0, 16);

    EXPECT_EQ(Encoding::hexDump(line, {.maxBytes = 16}), kFirstLine);
    EXPECT_EQ(Encoding::hexDump(kRequest.substr(0, 17), {.maxBytes = 16}), std::string(kFirstLine) + "... 1 more byte\n");
    EXPECT_EQ(Encoding::hexDump(std::string(line) + std::string(1234, 'A'), {.maxBytes = 16}), std::string(kFirstLine) + "... 1234 more bytes\n");
    EXPECT_EQ(Encoding::hexDump("GET", {.bytesPerLine = 4, .maxBytes = 2}), "00000000  47 45         |GE|\n... 1 more byte\n");   // in the middle of a line
}

TEST(EncodingHexDumpTests, ShowsNoByteForMaxBytesOfZero)
{
    EXPECT_EQ(Encoding::hexDump(kRequest, {.maxBytes = 0}), "... 29 more bytes\n");
    EXPECT_EQ(Encoding::hexDump("", {.maxBytes = 0}), "");
}

TEST(EncodingHexDumpTests, StopsAfter4096BytesByDefault)
{
    const std::string bytes(4097, 'A');
    const std::string whole = Encoding::hexDump(std::string_view(bytes).substr(1));

    EXPECT_EQ(std::ranges::count(whole, '\n'), 256);
    EXPECT_EQ(Encoding::hexDump(bytes), whole + "... 1 more byte\n");
    EXPECT_EQ(std::ranges::count(Encoding::hexDump(bytes, {.maxBytes = kNoLimit}), '\n'), 257);
}

// ── Allocation ───────────────────────────────────────────────────────────────────────────────────────────────────────

TEST(EncodingHexDumpTests, AllocatesOnce)
{
    // A string that grew would have twice its size as capacity, or more.
    for (std::size_t length = 1; length <= kRequest.size(); ++length) {
        const std::string whole = Encoding::hexDump(kRequest.substr(0, length));
        EXPECT_EQ(whole.capacity(), whole.size()) << length;
    }
    const std::string stopped = Encoding::hexDump(kRequest, {.maxBytes = 16});
    EXPECT_LT(stopped.capacity(), 2 * kFirstLine.size());
}
