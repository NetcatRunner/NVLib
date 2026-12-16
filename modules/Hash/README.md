# #️⃣ NVLib::Hash

Fast, non-cryptographic hashes and checksums: the same value on every platform, at compile time and at run time.

| | |
|---|---|
| **Target** | `NVLib::Hash`, header-only |
| **Depends on** | `NVLib::Core` |
| **Namespace** | `NVLib::Hash` |
| **Everything** | `#include <NVLib/Hash/Hash.hpp>` |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/Hash/Combine.hpp>` | One hash from several: `hashCombine()` of two hashes, `mix()`, which spreads an integer, `hashValues()` and `hashRange()`, for the `std::hash` of your own types. For the key of a table made of several fields |
| `<NVLib/Hash/Crc32.hpp>` | The checksums of text or bytes: `crc32()` (ZIP, gzip, PNG, Ethernet), `crc32c()` (iSCSI, ext4, Btrfs), the `Crc32` and `Crc32c` classes for data in pieces. To detect a corrupted file or packet |
| `<NVLib/Hash/Fnv1a.hpp>` | The FNV-1a hash of text or bytes: `fnv1a()` in 64 bits, `fnv1a32()` in 32 bits, the `Fnv1a` class for data in pieces, the `_hash` and `_hash32` literals. For names and identifiers |
| `<NVLib/Hash/StringHash.hpp>` | `StringHash`, the hash of a `std::unordered_map` or `std::unordered_set` of strings, to look up a `std::string_view` or a literal without allocating |
| `<NVLib/Hash/Wyhash.hpp>` | `wyhash()`, a fast 64-bit hash of text or bytes, with an optional `Seed`. For files, long keys and large tables |

## Example

```cpp
#include <NVLib/Hash/Hash.hpp>

#include <functional>
#include <print>
#include <string>
#include <string_view>
#include <unordered_set>

using NVLib::Hash::Literals::operator""_hash;

void run(std::string_view command)
{
    switch (NVLib::Hash::fnv1a(command)) {
        case "start"_hash: std::println("starting"); break;
        case "stop"_hash: std::println("stopping"); break;
        default: std::println("unknown command: {}", command); break;
    }
}

int main()
{
    run("start");   // starting
    run("jump");    // unknown command: jump

    // An identifier built in pieces, without joining them in a string.
    const auto id = NVLib::Hash::Fnv1a().update("textures").update("/").update("hero.png").value();
    std::println("{}", id == "textures/hero.png"_hash);   // true

    // The key of a large content, in a cache or a file: the same on every platform.
    std::println("{:#x}", NVLib::Hash::wyhash("the content of a file"));   // 0x8fe3592957039655

    // Its checksum, stored beside it, to detect later that it was corrupted.
    std::println("{:#x}", NVLib::Hash::crc32("the content of a file"));   // 0x2cbd85cb

    // One hash from two, where the order counts: a name and a size.
    std::println("{:#x}", NVLib::Hash::hashCombine("hero.png"_hash, 3));   // 0x5b9da3581e9e6575

    // A table of strings, searched with a piece of text: no std::string is built.
    const std::unordered_set<std::string, NVLib::Hash::StringHash, std::equal_to<>> commands = {"start", "stop"};
    std::println("{}", commands.contains(std::string_view("stop now").substr(0, 4)));   // true
}
```

> [!WARNING]
> `hashValues()` and `hashRange()` go through `std::hash`, which changes with the standard library: never store their result.
>
> These hashes and checksums do not resist chosen collisions: never use them for passwords, signatures, or a hash table fed by untrusted input.

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
