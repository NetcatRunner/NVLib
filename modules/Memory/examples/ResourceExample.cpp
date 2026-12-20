/// @file
/// @brief The std::pmr containers in an arena and in a buffer on the stack, with NVLib::Memory.

#include <NVLib/Memory/Resource.hpp>

#include <NVLib/Memory/Arena.hpp>
#include <NVLib/Memory/LinearAllocator.hpp>
#include <NVLib/Memory/Literals.hpp>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <memory_resource>
#include <print>
#include <string>
#include <vector>

namespace Memory = NVLib::Memory;

using Memory::Literals::operator""_KiB;

int main()
{
    constexpr int kFrames = 3;
    constexpr int kEnemies = 64;
    constexpr std::size_t kBlockSize = 64_KiB;
    constexpr std::size_t kBufferSize = 256;
    constexpr std::size_t kFewSamples = 16;    // 128 bytes: in the buffer
    constexpr std::size_t kManySamples = 64;   // 512 bytes: from the heap

    Memory::Arena frame{kBlockSize};
    Memory::ArenaResource resource{frame};

    // The lists of a frame live in its arena, and die before the next reset(); reserve() first, since a container that
    // grows leaves its old arrays behind.
    for (int index = 0; index < kFrames; ++index) {
        frame.reset();
        std::pmr::vector<int> nearby{&resource};
        nearby.reserve(kEnemies);
        for (int enemy = 0; enemy < kEnemies; ++enemy)
            nearby.push_back(enemy);
        std::println("frame {}: {} enemies nearby, {} bytes used, {} reserved", index, nearby.size(), frame.used(), frame.reserved());
    }
    // frame 0: 64 enemies nearby, 256 bytes used, 65536 reserved
    // frame 1: 64 enemies nearby, 256 bytes used, 65536 reserved
    // frame 2: 64 enemies nearby, 256 bytes used, 65536 reserved

    // The elements of a container use its resource too: these strings are in the arena.
    {
        std::pmr::vector<std::pmr::string> names{&resource};
        names.emplace_back("a name too long for the small buffer of a string");
        std::println("{} name, in the arena: {}", names.size(), names.front().get_allocator().resource() == &resource);
    }
    // 1 name, in the arena: true

    // A buffer on the stack, and the heap when it is full.
    alignas(std::max_align_t) std::array<std::byte, kBufferSize> storage{};
    Memory::LinearAllocator scratch{storage};
    Memory::LinearResource stack{scratch, std::pmr::new_delete_resource()};
    std::pmr::vector<double> samples{&stack};
    samples.reserve(kFewSamples);
    std::println("{} samples, in the buffer: {}", samples.capacity(), scratch.owns(samples.data()));   // 16 samples, in the buffer: true
    samples.reserve(kManySamples);
    std::println("{} samples, in the buffer: {}", samples.capacity(), scratch.owns(samples.data()));   // 64 samples, in the buffer: false

    return EXIT_SUCCESS;
}
