/// @file
/// @brief Temporary memory in the caller's buffer, without touching the heap, with NVLib::Memory.

#include <NVLib/Memory/LinearAllocator.hpp>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <print>

namespace Memory = NVLib::Memory;

namespace {

    struct Point final {
        float x;
        float y;
    };

}

int main()
{
    constexpr std::size_t kBufferSize = 1024;
    constexpr std::size_t kSampleCount = 128;
    constexpr std::size_t kTooMany = 1000;
    constexpr Point kCursor{.x = 1.5F, .y = 2.5F};

    // A buffer on the stack, aligned so that the first allocation needs no padding.
    alignas(std::max_align_t) std::array<std::byte, kBufferSize> storage{};
    Memory::LinearAllocator scratch{storage};

    // Temporary arrays, initialized to 0.
    if (const auto samples = scratch.createArray<float>(kSampleCount))
        std::println("{} samples at {}, {} bytes used", samples->size(), samples->front(), scratch.used());   // 128 samples at 0, 512 bytes used

    // A request that does not fit returns std::nullopt and changes nothing.
    const auto tooMany = scratch.createArray<float>(kTooMany);
    std::println("{} {}", tooMany.has_value(), scratch.used());   // false 512

    // A marker frees only what came after it.
    const Memory::LinearAllocator::Marker marker = scratch.mark();
    if (const Point* point = scratch.create<Point>(kCursor))
        std::println("({}, {}), {} bytes used", point->x, point->y, scratch.used());   // (1.5, 2.5), 520 bytes used
    scratch.rewind(marker);
    std::println("{} bytes used", scratch.used());   // 512 bytes used

    // Everything is freed at once.
    scratch.reset();
    std::println("{} of {} bytes used", scratch.used(), scratch.capacity());   // 0 of 1024 bytes used

    return EXIT_SUCCESS;
}
