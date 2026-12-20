# 🧠 NVLib::Memory

Allocators for code that cannot afford the general one: an audio callback, a game frame, a request, a parser. Memory is freed all at once, without locks, and under AddressSanitizer a read of freed memory stops the program. They complete `std::pmr`, and never wrap what it already gives.

| | |
|---|---|
| **Target** | `NVLib::Memory`, header-only |
| **Depends on** | `NVLib::Core` |
| **Namespace** | `NVLib::Memory` |
| **Everything** | `#include <NVLib/Memory/Memory.hpp>` |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/Memory/LinearAllocator.hpp>` | `LinearAllocator`, allocations in the caller's buffer, freed all at once or back to a marker, without touching the heap; `nullptr` when full. For audio callbacks, embedded targets and the temporary arrays of a hot loop |

## Example

```cpp
#include <NVLib/Memory/Memory.hpp>

#include <array>
#include <cstddef>
#include <print>

int main()
{
    alignas(std::max_align_t) std::array<std::byte, 1024> storage{};
    NVLib::Memory::LinearAllocator scratch{storage};

    // Temporary arrays, without touching the heap.
    if (const auto samples = scratch.createArray<float>(128))
        std::println("{} samples, {} bytes used", samples->size(), scratch.used());   // 128 samples, 512 bytes used

    // Full is a normal answer.
    std::println("{}", scratch.createArray<float>(1000).has_value());   // false

    // Everything is freed at once.
    scratch.reset();
    std::println("{} bytes used", scratch.used());   // 0 bytes used
}
```

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
