/// @file
/// @brief Finding the same content twice, and hashing with a seed, with NVLib::Hash.

#include <NVLib/Hash/Wyhash.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <print>
#include <string_view>
#include <unordered_map>

namespace Hash = NVLib::Hash;

namespace {

    struct Asset final {
        std::string_view name;
        std::string_view content;
    };

}

int main()
{
    // The assets of a game, stored once by content, whatever their names.
    constexpr std::array kAssets = {Asset{.name = "grass.png", .content = "green pixels"}, Asset{.name = "water.png", .content = "blue pixels"},
                                    Asset{.name = "lawn.png", .content = "green pixels"}};
    std::unordered_map<std::uint64_t, std::string_view> stored;
    for (const Asset& asset : kAssets) {
        const auto [entry, isNew] = stored.try_emplace(Hash::wyhash(asset.content), asset.name);
        if (isNew)
            std::println("{}: stored", asset.name);   // grass.png: stored, then water.png: stored
        else
            std::println("{}: the same as {}", asset.name, entry->second);   // lawn.png: the same as grass.png
    }

    // The same value on every platform and in every version: it can be written in a file.
    constexpr std::uint64_t kKey = Hash::wyhash("NVLib");
    std::println("{:#018x}", kKey);   // 0x24623fb82ceaefad

    // Another seed, another hash function.
    constexpr Hash::Seed kOtherTable{42};
    std::println("{:#018x}", Hash::wyhash("NVLib", kOtherTable));   // 0xc2fac85981e38423

    // Bytes: a packet, the content of a file.
    constexpr std::array kPacket = {std::byte{0x4E}, std::byte{0x56}, std::byte{0x00}, std::byte{0xFF}};
    std::println("{:#018x}", Hash::wyhash(kPacket));   // 0x53f5241b8d79c9d5

    return EXIT_SUCCESS;
}
