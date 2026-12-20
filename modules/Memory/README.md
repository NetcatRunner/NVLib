# 🧠 NVLib::Memory

Allocators for code that cannot afford the general one: an audio callback, a game frame, a request, a parser, objects created and destroyed all the time. Memory is freed all at once or recycled, without locks, and under AddressSanitizer a read of freed memory stops the program. They complete `std::pmr`, and never wrap what it already gives.

| | |
|---|---|
| **Target** | `NVLib::Memory`, header-only |
| **Depends on** | `NVLib::Core` |
| **Namespace** | `NVLib::Memory` |
| **Everything** | `#include <NVLib/Memory/Memory.hpp>` |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/Memory/Arena.hpp>` | `Arena`, memory freed all at once, in blocks that grow and that `reset()` keeps: from the second frame on, the same work allocates nothing. `rewind()` to a marker, `ArenaScope` for the temporary memory of a scope. For the objects of a frame, a request or a parsed file |
| `<NVLib/Memory/ArenaObject.hpp>` | `ArenaObject`, the types an arena can forget, whose destructor does nothing: those that `create()` and `createArray()` accept. To check a type of your own where it is declared |
| `<NVLib/Memory/LinearAllocator.hpp>` | `LinearAllocator`, allocations in the caller's buffer, freed all at once or back to a marker, without touching the heap; `nullptr` when full. For audio callbacks, embedded targets and the temporary arrays of a hot loop |
| `<NVLib/Memory/Literals.hpp>` | `64_KiB`, `4_MiB`, `1_GiB`: sizes in powers of two, as `std::size_t`; a size that does not fit does not compile |
| `<NVLib/Memory/Pool.hpp>` | `Pool<T>`, objects of one type created and destroyed in any order, in constant time, at addresses that never move: a destroyed object leaves its slot to the next, and the pool grows by chunks. Any type, with its destructor; `makeUnique()` gives a `std::unique_ptr` that gives the object back. For particles, tree nodes, connections, jobs |
| `<NVLib/Memory/Resource.hpp>` | `ArenaResource` and `LinearResource`, the `std::pmr::memory_resource` of an arena and of a linear allocator: a `std::pmr::vector` or a `std::pmr::string` allocates in them, its elements too. `deallocate()` gives nothing back, so `reserve()` first; a full `LinearResource` asks its upstream. For the temporary lists of a frame |

## Example

```cpp
#include <NVLib/Memory/Memory.hpp>

#include <array>
#include <cstddef>
#include <print>
#include <string>
#include <vector>

using NVLib::Memory::Literals::operator""_KiB;

int main()
{
    // The memory of a frame, freed at each frame: its blocks stay, and the next frames allocate nothing.
    NVLib::Memory::Arena frame{64_KiB};
    for (int index = 0; index < 3; ++index) {
        frame.reset();
        const auto particles = frame.createArray<float>(1000);
        std::println("{} particles, {} bytes reserved", particles.size(), frame.reserved());   // 1000 particles, 65536 bytes reserved
    }

    // The standard containers in the arena, through std::pmr.
    NVLib::Memory::ArenaResource resource{frame};
    std::pmr::vector<int> indices{&resource};
    indices.reserve(100);
    std::println("{} indices, {} bytes used", indices.capacity(), frame.used());   // 100 indices, 4400 bytes used

    // Temporary arrays in the caller's buffer, without touching the heap.
    alignas(std::max_align_t) std::array<std::byte, 1024> storage{};
    NVLib::Memory::LinearAllocator scratch{storage};
    if (const auto samples = scratch.createArray<float>(128))
        std::println("{} samples, {} bytes used", samples->size(), scratch.used());   // 128 samples, 512 bytes used

    // Full is a normal answer.
    std::println("{}", scratch.createArray<float>(1000).has_value());   // false

    // Everything is freed at once.
    scratch.reset();
    std::println("{} bytes used", scratch.used());   // 0 bytes used

    // Objects of one type, recycled: a destroyed object leaves its slot to the next one.
    NVLib::Memory::Pool<std::string> names;
    const auto name = names.makeUnique("player");
    std::println("{}: {} of {} slots", *name, names.size(), names.capacity());   // player: 1 of 64 slots
}
```

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
