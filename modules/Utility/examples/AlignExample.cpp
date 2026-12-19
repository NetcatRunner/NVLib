/// @file
/// @brief Rounding the sizes of a GPU buffer and the offsets of a mapped file to an alignment, with NVLib::Utility.

#include <NVLib/Utility/Align.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <print>

namespace Utility = NVLib::Utility;

namespace {

    /// The data of one object for a shader: a matrix and a texture offset, 72 bytes.
    struct ObjectUniforms final {
        std::array<std::array<float, 4>, 4> model{};
        std::array<float, 2> textureOffset{};
    };

}

int main()
{
    // One uniform buffer for every object: each one starts on the alignment that the device asks for.
    constexpr std::size_t kMinUniformAlignment = 256;
    constexpr std::size_t kStride = Utility::alignUp(sizeof(ObjectUniforms), kMinUniformAlignment);
    std::println("{} bytes, stride {}", sizeof(ObjectUniforms), kStride);   // 72 bytes, stride 256

    // A file is mapped from the start of a page: the record is found further in the mapping.
    constexpr std::uint64_t kPageSize = 4096;
    constexpr std::uint64_t kRecordOffset = 10'000;
    constexpr std::uint64_t kMapFrom = Utility::alignDown(kRecordOffset, kPageSize);
    std::println("map from {}, record at {} in the mapping", kMapFrom, kRecordOffset - kMapFrom);   // map from 8192, record at 1808 in the mapping

    // The padding before the next 8-byte field of a binary format.
    constexpr std::uint32_t kHeaderSize = 13;
    constexpr std::uint32_t kFieldAlignment = 8;
    std::println("{} bytes of padding", Utility::paddingTo(kHeaderSize, kFieldAlignment));   // 3 bytes of padding

    // An address, before an aligned SIMD load of 8 floats.
    constexpr std::size_t kSimdAlignment = 32;
    alignas(kSimdAlignment) const std::array<float, kSimdAlignment / sizeof(float)> samples{};
    std::println("{} {}", Utility::isAligned(samples.data(), kSimdAlignment), Utility::isAligned(&samples.at(1), kSimdAlignment));   // true false

    // A size that comes from outside is checked before it is aligned.
    constexpr std::uint32_t kReceived = std::numeric_limits<std::uint32_t>::max() - 2;
    const bool alignable = Utility::paddingTo(kReceived, kFieldAlignment) <= std::numeric_limits<std::uint32_t>::max() - kReceived;
    std::println("{}", alignable);   // false

    return EXIT_SUCCESS;
}
