/// @file
/// @brief Detecting a corrupted file or packet, at once or block by block, with NVLib::Hash.

#include <NVLib/Hash/Crc32.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <print>
#include <string>
#include <string_view>

namespace Hash = NVLib::Hash;

namespace {

    /// A save file: its content, and the checksum written with it.
    struct Save final {
        std::uint32_t checksum = 0;
        std::string content;
    };

    Save save(std::string_view content)
    {
        return {.checksum = Hash::crc32(content), .content = std::string(content)};
    }

    bool isIntact(const Save& save)
    {
        return Hash::crc32(save.content) == save.checksum;
    }

}

int main()
{
    // A save file that checks itself.
    Save game = save("level=7;gold=120");
    std::println("{}", isIntact(game));   // true
    game.content.pop_back();              // the end is lost in a crash
    std::println("{}", isIntact(game));   // false

    // The checksum that a format asks for: the last 4 bytes of every PNG file.
    constexpr std::uint32_t kPngEnd = Hash::crc32("IEND");
    std::println("{:#010x}", kPngEnd);   // 0xae426082

    // A large file, read block by block: the checksum of the whole.
    Hash::Crc32 checksum;
    for (const std::string_view block : {"level=7;", "gold=", "120"})
        checksum.update(block);
    std::println("{}", checksum.value() == Hash::crc32("level=7;gold=120"));   // true

    // Bytes, with CRC-32C, for a network protocol.
    constexpr std::array kPacket = {std::byte{0x4E}, std::byte{0x56}, std::byte{0x00}, std::byte{0xFF}};
    std::println("{:#010x}", Hash::crc32c(kPacket));   // 0x1acb3da1

    return EXIT_SUCCESS;
}
