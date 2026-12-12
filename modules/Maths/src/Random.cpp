#include <NVLib/Maths/Random.hpp>

#include <cstdint>
#include <random>

namespace NVLib::Maths {

    Random Random::fromEntropy()
    {
        std::random_device device;   // 32 bits per call: two calls make the 64-bit seed
        constexpr int kHalfBits = 32;
        const auto high = static_cast<std::uint64_t>(device());
        const auto low = static_cast<std::uint64_t>(device());
        return Random{(high << kHalfBits) | low};
    }

}
