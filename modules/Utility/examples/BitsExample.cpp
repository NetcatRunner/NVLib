/// @file
/// @brief Reading the fields of a network header, and walking over the bits of a mask, with NVLib::Utility.

#include <NVLib/Utility/Bits.hpp>

#include <array>
#include <cstdint>
#include <cstdlib>
#include <print>
#include <string_view>

namespace Utility = NVLib::Utility;

int main()
{
    // The fields of an IPv4 header, named once.
    constexpr Utility::BitRange kVersion{.offset = 28, .count = 4};
    constexpr Utility::BitRange kTotalLength{.offset = 0, .count = 16};
    constexpr std::uint32_t kHeader = 0x4500003C;
    constexpr std::uint32_t kLargestPacket = 1500;
    std::println("version {}, {} bytes", Utility::extractBits(kHeader, kVersion), Utility::extractBits(kHeader, kTotalLength));   // version 4, 60 bytes
    std::println("{:#x}", Utility::insertBits(kHeader, kTotalLength, kLargestPacket));   // 0x450005dc

    // The components of an entity, one bit each: only those it has are visited.
    constexpr std::array<std::string_view, 4> kComponents = {"position", "velocity", "sprite", "sound"};
    std::uint64_t mask = 0;
    mask = Utility::setBit(mask, 0);
    mask = Utility::setBit(mask, 2);
    for (const unsigned component : Utility::setBits(mask))
        std::println("{}", kComponents.at(component));   // position, then sprite

    // One bit at a time.
    std::println("{}", Utility::hasBit(mask, 2));   // true
    mask = Utility::toggleBit(Utility::clearBit(mask, 0), 3);
    std::println("{:#b}", mask);   // 0b1100

    // The lowest bits of an address: its offset in a page of 4096 bytes.
    constexpr std::uint32_t kAddress = 0x12345;
    constexpr unsigned kPageBits = 12;
    std::println("{:#x}", kAddress & Utility::lowBits<std::uint32_t>(kPageBits));   // 0x345

    return EXIT_SUCCESS;
}
