# 🧩 NVLib::Utility

Small helpers of the language that every project rewrites: typed, `constexpr`, and at no cost at run time. They complete the standard library, and never wrap what it already gives.

| | |
|---|---|
| **Target** | `NVLib::Utility`, header-only |
| **Depends on** | `NVLib::Core` |
| **Namespace** | `NVLib::Utility` |
| **Everything** | `#include <NVLib/Utility/Utility.hpp>` |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/Utility/Align.hpp>` | `alignUp()`, `alignDown()`, `paddingTo()` and `isAligned()`: a size, an offset or an address rounded to a power of two, in the type of the value. For allocators, GPU buffers, mapped files and binary formats |
| `<NVLib/Utility/BitField.hpp>` | `BitField`, a named bit field packed in an integer, with the same layout on every compiler. For sort keys, identifiers and packed messages |
| `<NVLib/Utility/Bits.hpp>` | Beside `<bit>`: `hasBit()`, `setBit()`, `clearBit()`, `toggleBit()`; `extractBits()`, `insertBits()` and `lowBits()` for a range of bits; `setBits()`, to iterate over the set bits. For network headers, registers and masks |
| `<NVLib/Utility/Flags.hpp>` | `Flags<E>`, a typed set of flags over an `enum class`, and `NVLIB_ENABLE_FLAGS`, which gives the enum `\|` and `~`. For options, permissions and the flags of a C API |
| `<NVLib/Utility/ScopeGuard.hpp>` | `ScopeGuard`, a function run at the end of the scope unless released, and `NVLIB_DEFER { … };`, its form without a name. For C handles, restored states and half-made changes |
| `<NVLib/Utility/StrongType.hpp>` | `StrongType<T, Tag>`, a `T` with a type of its own, at no cost: compared, ordered and hashed like `T`, never mixed with another. For identifiers that cannot be swapped |

## Example

```cpp
#include <NVLib/Utility/Utility.hpp>

#include <cstdint>
#include <print>
#include <string_view>

enum class Permission : std::uint8_t { Read = 1, Write = 2, Execute = 4 };
NVLIB_ENABLE_FLAGS(Permission)

void open(std::string_view path, NVLib::Utility::Flags<Permission> permissions)
{
    std::println("{}: {}", path, permissions.has(Permission::Write) ? "read and write" : "read only");
}

int main()
{
    open("save.dat", Permission::Read | Permission::Write);   // save.dat: read and write
    open("readme.txt", Permission::Read);                     // readme.txt: read only

    // The version of an IPv4 header: 4 bits from bit 28.
    std::println("{}", NVLib::Utility::extractBits(0x4500003Cu, {.offset = 28, .count = 4}));   // 4

    // The indexes of the set bits of a mask.
    for (const unsigned index : NVLib::Utility::setBits(0b1010u))
        std::println("{}", index);   // 1, then 3
}
```

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
