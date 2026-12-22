# 🆔 NVLib::Uuid

Unique identifiers of 16 bytes, by RFC 9562: a row of a database, a file, an asset, a session, a message. A value instead of a string of 36 characters: nothing to allocate, fast to compare, and one key for the upper and lower case of the same identifier. The type and its text are `constexpr`; the generation keeps no hidden state.

| | |
|---|---|
| **Target** | `NVLib::Uuid`, compiled (`libNVLibUuid`) |
| **Depends on** | `NVLib::Core` |
| **Namespace** | `NVLib::Uuid` |
| **Everything** | `#include <NVLib/Uuid/Uuid.hpp>` |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/Uuid/Format.hpp>` | `std::format` and `std::print` for `Uuid`, without allocating, with the width, the alignment and the precision of a string (`{:>40}`, `{:.8}`). For logs and tables |
| `<NVLib/Uuid/Type.hpp>` | `Uuid`, the identifier: its `bytes()`, `isNil()` and `version()`, compared, ordered and hashed by value. `parse()` and `toString()`, its canonical text, read in either case and written in lower case. The `_uuid` literal reads it at compile time; a wrong one does not compile. For keys, files, requests and constants of the code |
| `<NVLib/Uuid/V4.hpp>` | `generateV4()`, a random identifier (version 4), from the randomness of the system, or from a generator of yours whose results are full words (`RandomWords`), faster in large numbers and reproducible in a test. For files, messages, sessions and rows |
| `<NVLib/Uuid/V7.hpp>` | `generateV7()`, an identifier that starts with its date (version 7), of now or of a `Timestamp`, and `V7Generator`, whose identifiers strictly increase, even within one millisecond or when the clock goes back. `timestamp()` reads the date back. For the primary keys of a database, orders and events |

## Example

```cpp
#include <NVLib/Uuid/Uuid.hpp>

#include <print>
#include <string_view>
#include <unordered_map>

namespace Uuid = NVLib::Uuid;

using NVLib::Uuid::Literals::operator""_uuid;

int main()
{
    // An identifier known in the code, and a table by identifier.
    constexpr Uuid::Uuid kAlice = "f81d4fae-7dec-11d0-a765-00a0c91e6bf6"_uuid;
    const std::unordered_map<Uuid::Uuid, std::string_view> users = {{kAlice, "Alice"}};

    // A new one, random, from the system: no counter to share, nothing to seed.
    const Uuid::Uuid session = Uuid::generateV4();
    std::println("version {}, {}", session.version(), session != Uuid::generateV4());   // version 4, true

    // Primary keys in the order of their creation: one generator per thread or per table.
    Uuid::V7Generator keys;
    const Uuid::Uuid first = keys.next();
    std::println("version {}, {}", first.version(), first < keys.next());   // version 7, true

    // From a request, in either case: the same identifier.
    if (const auto id = Uuid::parse("F81D4FAE-7DEC-11D0-A765-00A0C91E6BF6"))
        std::println("{} is {}", *id, users.at(*id));   // f81d4fae-7dec-11d0-a765-00a0c91e6bf6 is Alice

    // Strict reading: only the canonical form.
    std::println("{}", Uuid::parse("{f81d4fae-7dec-11d0-a765-00a0c91e6bf6}").has_value());   // false

    // The first characters, for a log, and the version.
    std::println("{:.8}, version {}", kAlice, kAlice.version());   // f81d4fae, version 1

    // Nil by default: only zeros.
    std::println("{}", Uuid::Uuid().isNil());   // true
}
```

> [!WARNING]
> A `Uuid` identifies, it does not protect: never use one as a token or a secret, the Crypto module makes those.
>
> A version 7 identifier tells its date to anyone who sees it: never use `generateV7()` or `V7Generator` when it must stay private.
>
> `generateV4(generator)` is only as unique as its seed: never use a fixed seed outside a test.
>
> `std::hash` changes with the standard library: never store or send the hash of a `Uuid`.

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
