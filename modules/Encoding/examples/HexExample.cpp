/// @file
/// @brief Hexadecimal with NVLib::Encoding: logs, MAC addresses, keys and file signatures.

#include <NVLib/Encoding/Hex.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <print>
#include <span>

namespace Encoding = NVLib::Encoding;

using NVLib::Encoding::Literals::operator""_hex;

namespace {

    /// Whether `file` starts with the signature of a PNG image.
    bool isPng(std::span<const std::byte> file)
    {
        constexpr auto kPngSignature = "89504e470d0a1a0a"_hex;
        return file.size() >= kPngSignature.size() && std::ranges::equal(file.first(kPngSignature.size()), kPngSignature);
    }

}

int main()
{
    // Bytes in a log.
    std::println("{}", Encoding::toHex("NVLib"));   // 4e564c6962

    // A MAC address, as people read it.
    constexpr std::array kMac = {std::byte{0x00}, std::byte{0x1A}, std::byte{0x2B}, std::byte{0x3C}, std::byte{0x4D}, std::byte{0x5E}};
    std::println("{}", Encoding::toHex(kMac, {.uppercase = true, .separator = ":"}));   // 00:1A:2B:3C:4D:5E

    // A 16-byte key from a configuration file, without allocating.
    constexpr std::size_t kKeySize = 16;
    const auto key = Encoding::fromHexArray<kKeySize>("000102030405060708090a0b0c0d0e0f");
    std::println("{}", key.has_value());                                        // true
    std::println("{}", Encoding::fromHexArray<kKeySize>("0001").has_value());   // false

    // Input from outside: either case, nothing else.
    if (const auto bytes = Encoding::fromHex("DEADbeef"))
        std::println("{} bytes", bytes->size());                           // 4 bytes
    std::println("{}", Encoding::fromHex("0xDEADBEEF").has_value());       // false

    // Bytes known at compile time: the start of a PNG file.
    constexpr auto kHeader = "89504e470d0a1a0a0000000d49484452"_hex;
    std::println("{}", isPng(kHeader));   // true

    return EXIT_SUCCESS;
}
