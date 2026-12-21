/// @file
/// @brief Reading bytes with NVLib::Encoding: a network packet, a damaged file, a part of a file and a long buffer.

#include <NVLib/Encoding/HexDump.hpp>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <print>
#include <string>

namespace Encoding = NVLib::Encoding;

int main()
{
    // A packet that the other side refuses: every byte, with the line breaks that a log hides.
    std::print("{}", Encoding::hexDump("GET / HTTP/1.1\r\nHost: a.b\r\n\r\n"));
    // 00000000  47 45 54 20 2f 20 48 54  54 50 2f 31 2e 31 0d 0a  |GET / HTTP/1.1..|
    // 00000010  48 6f 73 74 3a 20 61 2e  62 0d 0a 0d 0a           |Host: a.b....|

    // A PNG file copied as text: its signature is 89 50 4e 47 0d 0a 1a 0a, and the 0d is gone.
    constexpr std::array kDamaged = {std::byte{0x89}, std::byte{0x50}, std::byte{0x4E}, std::byte{0x47}, std::byte{0x0A}, std::byte{0x1A}, std::byte{0x0A}};
    constexpr std::size_t kSignatureSize = 8;
    std::print("{}", Encoding::hexDump(kDamaged, {.bytesPerLine = kSignatureSize}));
    // 00000000  89 50 4e 47  0a 1a 0a     |.PNG...|

    // A part of a file, with its offsets in the file.
    constexpr std::size_t kChunkOffset = 0x100;
    std::print("{}", Encoding::hexDump("IDATx", {.firstOffset = kChunkOffset}));
    // 00000100  49 44 41 54 78                                    |IDATx|

    // A long buffer in a log: the start, then how many bytes are left.
    const std::string body(1250, 'A');
    constexpr std::size_t kLogged = 16;
    std::print("{}", Encoding::hexDump(body, {.maxBytes = kLogged}));
    // 00000000  41 41 41 41 41 41 41 41  41 41 41 41 41 41 41 41  |AAAAAAAAAAAAAAAA|
    // ... 1234 more bytes

    return EXIT_SUCCESS;
}
