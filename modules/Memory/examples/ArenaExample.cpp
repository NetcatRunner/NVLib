/// @file
/// @brief The memory of a frame, freed all at once and kept for the next frame, with NVLib::Memory.

#include <NVLib/Memory/Arena.hpp>

#include <NVLib/Memory/Literals.hpp>

#include <cstddef>
#include <cstdlib>
#include <print>
#include <span>
#include <string_view>

namespace Memory = NVLib::Memory;

using Memory::Literals::operator""_KiB;

namespace {

    struct Particle final {
        float x;
        float y;
    };

}

int main()
{
    constexpr std::size_t kFrames = 3;
    constexpr std::size_t kParticleCount = 1000;

    // The first block holds 4 KiB; a larger request gets a block of its own.
    Memory::Arena frame{4_KiB};

    // Each frame frees the previous one at once and keeps its blocks: after the first, nothing more is reserved.
    for (std::size_t index = 0; index < kFrames; ++index) {
        frame.reset();
        const std::span<Particle> particles = frame.createArray<Particle>(kParticleCount);
        const std::string_view name = frame.copy("frame");
        std::println("{} {}: {} particles, {} bytes used, {} reserved", name, index, particles.size(), frame.used(), frame.reserved());
    }
    // frame 0: 1000 particles, 8005 bytes used, 12096 reserved
    // frame 1: 1000 particles, 8005 bytes used, 12096 reserved
    // frame 2: 1000 particles, 8005 bytes used, 12096 reserved

    // A scope frees only what was allocated in it.
    {
        const Memory::ArenaScope scratch{frame};
        const std::span<int> indices = frame.createArray<int>(kParticleCount);
        std::println("{} indices, {} bytes used", indices.size(), frame.used());   // 1000 indices, 12008 bytes used
    }
    std::println("{} bytes used", frame.used());   // 8005 bytes used

    // After a peak, release() gives the blocks back to the system.
    frame.release();
    std::println("{} bytes used, {} reserved", frame.used(), frame.reserved());   // 0 bytes used, 0 reserved

    return EXIT_SUCCESS;
}
