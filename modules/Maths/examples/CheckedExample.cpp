/// @file
/// @brief Checked and saturating integer arithmetic, and safe conversions, with NVLib::Maths.

#include <NVLib/Maths/Checked.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <optional>
#include <print>

int main()
{
    namespace Maths = NVLib::Maths;

    // The size of a buffer read from a file header: a hostile count would overflow, and the buffer be too small.
    constexpr std::size_t kElementSize = 16;
    constexpr std::size_t kSaneCount = 1000;
    constexpr std::size_t kHostileCount = std::numeric_limits<std::size_t>::max() / 4;
    for (const std::size_t count : {kSaneCount, kHostileCount}) {
        if (const std::optional<std::size_t> bytes = Maths::checkedMul(count, kElementSize))
            std::println("{} bytes", *bytes);   // 16000 bytes
        else
            std::println("overflow: rejected");   // overflow: rejected
    }

    // A health bar that stops at its limits instead of wrapping around.
    constexpr std::uint8_t kHealth = 200;
    constexpr std::uint8_t kPotion = 100;
    constexpr std::uint8_t kHit = 250;
    std::println("{} {}", Maths::saturatingAdd(kHealth, kPotion), Maths::saturatingSub(kHealth, kHit));   // 255 0

    // A port number from a 64-bit configuration value: 8080 fits in 16 bits, 70000 does not.
    constexpr std::int64_t kPort = 8080;
    constexpr std::int64_t kBadPort = 70000;
    std::println("{} {}", Maths::narrow<std::uint16_t>(kPort).has_value(), Maths::narrow<std::uint16_t>(kBadPort).has_value());   // true false

    // Everything works at compile time.
    static_assert(!Maths::checkedAdd(std::numeric_limits<int>::max(), 1));

    return EXIT_SUCCESS;
}
