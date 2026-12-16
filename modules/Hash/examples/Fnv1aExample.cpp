/// @file
/// @brief Hashing text and bytes, at once or in pieces, and switching on strings, with NVLib::Hash.

#include <NVLib/Hash/Fnv1a.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <print>
#include <string_view>

namespace Hash = NVLib::Hash;
using NVLib::Hash::Literals::operator""_hash;
using NVLib::Hash::Literals::operator""_hash32;

namespace {

    /// A command line interpreter: switch on a string, with the hashes computed at compile time.
    void run(std::string_view command)
    {
        switch (Hash::fnv1a(command)) {
            case "start"_hash: std::println("{}: starting", command); break;
            case "stop"_hash: std::println("{}: stopping", command); break;
            case "status"_hash: std::println("{}: running", command); break;
            default: std::println("{}: unknown command", command); break;
        }
    }

    /// The identifier of an asset, without building the string "folder/name".
    std::uint64_t assetId(std::string_view folder, std::string_view name)
    {
        return Hash::Fnv1a().update(folder).update("/").update(name).value();
    }

}

int main()
{
    for (const std::string_view command : {"start", "status", "jump", "stop"})
        run(command);   // start: starting, status: running, jump: unknown command, stop: stopping

    // The same value at compile time and at run time, on every platform.
    constexpr std::uint64_t kId = Hash::fnv1a("NVLib");
    std::println("{:#018x}", kId);   // 0x16ae270d573d6a0c

    // In pieces, the hash of the whole.
    std::println("{}", assetId("textures", "hero.png") == "textures/hero.png"_hash);   // true

    // Bytes: a packet, the content of a file.
    constexpr std::array kPacket = {std::byte{0x4E}, std::byte{0x56}, std::byte{0x00}, std::byte{0xFF}};
    std::println("{:#018x}", Hash::fnv1a(kPacket));   // 0x8ab2b3c5c56f9b20

    // 32 bits, for a file format or a network message that has no room for 64.
    std::println("{:#010x}", "textures/hero.png"_hash32);   // 0xea47d7c7

    return EXIT_SUCCESS;
}
