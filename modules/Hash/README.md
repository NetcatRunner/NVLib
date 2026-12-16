# #️⃣ NVLib::Hash

Fast, non-cryptographic hashing: the same value on every platform, at compile time and at run time.

| | |
|---|---|
| **Target** | `NVLib::Hash`, header-only |
| **Depends on** | `NVLib::Core` |
| **Namespace** | `NVLib::Hash` |
| **Everything** | `#include <NVLib/Hash/Hash.hpp>` |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/Hash/Fnv1a.hpp>` | The FNV-1a hash of text or bytes: `fnv1a()` in 64 bits, `fnv1a32()` in 32 bits, the `Fnv1a` class for data in pieces, the `_hash` and `_hash32` literals |

## Example

```cpp
#include <NVLib/Hash/Fnv1a.hpp>

#include <print>
#include <string_view>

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
}
```

> [!WARNING]
> FNV-1a does not resist chosen collisions: never use it for passwords, signatures, or a hash table fed by untrusted input.

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
