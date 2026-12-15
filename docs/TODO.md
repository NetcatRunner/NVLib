# TODO: 0.6.0, Foundations

What the next version holds, module by module. [ROADMAP.md](ROADMAP.md) gives the direction of the library; this page
details the version in progress, and is rewritten for each one. The exact API, the edge cases and the acceptance
criteria of an element are fixed in its issue.

**The goal:** the small building blocks that the next modules, a game engine and everyday code all need, ready before
Parser, Log and Crypto so that none of them writes its own.

## Rules of the version

- Seven modules like Hash, each a library of its own that **depends only on `NVLib::Core`**.
- **Nothing the standard already gives.** We complete C++23, we do not rewrite it: the column "Already in the standard"
  says what to use instead.
- Generic through templates and concepts, `constexpr` wherever the computation allows it, header-only unless there is
  something to compile.
- No exceptions and no hidden allocation: a failure that comes from the data is a `std::optional` or a `std::expected`;
  a mistake of the caller is an `assert`.
- A container or an allocator claims to be fast only with a benchmark against its `std` equivalent, in its issue.
- For each element: documentation, tests of every edge case (under `asan` too), an example, its line in the changelog.

| Order | Module | What it brings | Already in the standard |
|---|---|---|---|
| 1 | Hash | Fast hashes of bytes, checksums, combined hashes | `std::hash`, different on each platform |
| 2 | Utility | Typed flags, bits, alignment, strong types, scope guards | `<bit>`: `popcount()`, `rotl()`, `bit_ceil()`, `byteswap()` |
| 3 | Memory | Arena, linear and pool allocators | `std::unique_ptr`, `std::pmr` |
| 4 | Container | Containers without allocation, with stable keys, or of bounded size | `std::vector`, `std::flat_map`, `std::span` |
| 5 | Unicode | UTF-8, UTF-16 and UTF-32 | Nothing usable: `<codecvt>` is deprecated |
| 6 | Encoding | Hexadecimal, Base64, Base32, URL encoding | Nothing |
| 7 | Uuid | UUID v4 and v7 | Nothing |

## Hash

Completes the module: today, `fnv1a()` and the `_hash` literal. Frozen algorithms: the same value on every platform and
in every version, at compile time and at run time.

- [ ] `fnv1a()` of bytes, `fnv1a32()` with its `_hash32` literal, and `Fnv1a`, the same hash of data that arrives in
  pieces (`Fnv1a.hpp`)
- [ ] `wyhash()`: the fast 64-bit hash for tables and large data, with an optional seed (`Wyhash.hpp`)
- [ ] `crc32()` and `crc32c()`: the checksums of ZIP, PNG, Ethernet and ext4, to detect a corrupted file or packet,
  computed at once or block by block (`Crc32.hpp`)
- [ ] `mix()`, `hashCombine()`, `hashValues()` and `hashRange()`: one hash from several values, where the order counts,
  for the key of a `std::unordered_map` made of several fields (`Combine.hpp`)
- [ ] `StringHash`: looks up a `std::string_view` in a table of `std::string` without allocating (`StringHash.hpp`)

Not here: cryptographic hashes (SHA-2, BLAKE2b), which belong to Crypto.

## Utility

What is tedious and risky to write again in each project. Header-only.

- [ ] `Flags<E>`: a set of the values of an `enum class`, typed and as small as the enum: `|`, `&`, `^`, `~`, `has()`,
  `set()`, `clear()`, `toggle()`. An enum opts in, so the operators never apply to another one (`Flags.hpp`)
- [ ] Bits, beside `<bit>`: test, set, clear and toggle one bit, read and write a field of several bits, walk over the
  bits set (`Bits.hpp`)
- [ ] `BitField`: several named values packed in one integer, with a layout that does not depend on the compiler: sort
  keys, identifiers (`BitField.hpp`)
- [ ] `alignUp()`, `alignDown()`, `isAligned()` and `paddingTo()` (`Align.hpp`)
- [ ] `StrongType<T, Tag>`: a `UserId` that cannot be passed for an `OrderId`, at no cost (`StrongType.hpp`)
- [ ] `ScopeGuard`: runs a function at the end of the scope, whatever the path out, unless `release()` is called: the
  `defer` of other languages, for C APIs without a destructor. `NVLIB_DEFER { … };` is its short form
  (`ScopeGuard.hpp`)

## Memory

Allocators for code that cannot afford the general one (a frame of a game, a parser, a request).
Not thread-safe: one allocator per thread. A full allocator gives `nullptr`.

- [ ] `LinearAllocator`: hands out a buffer given by the caller, piece by piece, and frees everything at once; a marker
  rewinds to an earlier point. Never allocates (`LinearAllocator.hpp`)
- [ ] `Arena`: the same, but grows by blocks and keeps them after a `reset()`: after the first frames, no allocation at
  all. `ArenaScope` frees the temporary memory of a scope (`Arena.hpp`)
- [ ] `Pool<T>`: objects of one type, created and destroyed in any order in constant time, at addresses that never move
  (`Pool.hpp`)
- [ ] A `std::pmr::memory_resource` over `Arena` and `LinearAllocator`, so that the standard containers can use them
  (`Resource.hpp`)
- [ ] Size literals: `64_KiB`, `4_MiB`, `1_GiB` (`Literals.hpp`)

To settle in the issues: what `Arena` and `Pool` bring over `std::pmr::monotonic_buffer_resource` and
`unsynchronized_pool_resource`, with a benchmark. Without a clear gain, we document the standard ones instead.

## Container

What `std` lacks for code where an allocation or a cache miss counts. They behave like the standard containers:
iterators, ranges, `std::span`, move-only types, and elements destroyed exactly once.

- [ ] `StaticVector<T, N>`: a vector of at most `N` elements, without any allocation, usable in `constexpr`. The
  `std::inplace_vector` of C++26, today (`StaticVector.hpp`)
- [ ] `SmallVector<T, N>`: a vector that allocates only beyond `N` elements, for lists that are nearly always short
  (`SmallVector.hpp`)
- [ ] `RingBuffer<T>`: a queue of fixed capacity in one block; when full, it refuses the new element or overwrites the
  oldest, as the caller chooses: histories, last messages, audio (`RingBuffer.hpp`)
- [ ] `Handle<T>`: an index and a generation in a small typed value; the handle of a removed element is detected, never
  mistaken for the one that took its place (`Handle.hpp`)
- [ ] `SlotMap<T>`: elements reached by their `Handle`: insertion, removal and access in constant time, elements
  contiguous in memory. For entities, textures, sounds, connections (`SlotMap.hpp`)
- [ ] `SparseSet<T>`: values by integer key, contiguous to walk over, constant time to find: the component storage of an
  ECS (`SparseSet.hpp`)
- [ ] `EnumArray<E, T>`: one value per value of an enum; forgetting one does not compile (`EnumArray.hpp`)
- [ ] `LruCache<Key, Value>`: a bounded cache that forgets what was used least recently: glyphs, responses, assets
  (`LruCache.hpp`)
- [ ] `findPtr()` and `findOr()`: lookups in a map of the standard, without an iterator and without an insertion
  (`Lookup.hpp`)

Not here: queues between threads (`BlockingQueue`, `SpscQueue`), which belong to Concurrency.

## Unicode

Text between the encodings, for everything that leaves the program: Windows and its UTF-16, files, the network. Without
locale, `constexpr`. NVLib keeps `std::string` and `std::string_view` in UTF-8.

- [ ] `isValidUtf8()`, where the first error is, and `toValidUtf8()`, which repairs: overlong forms, surrogates and cut
  sequences are refused (`Utf8.hpp`)
- [ ] Walking over the code points of a text, as a range of `char32_t` without a copy, counting them, and cutting a text
  without breaking one (`CodePoints.hpp`)
- [ ] Conversions between UTF-8, UTF-16 and UTF-32, in two versions: strict, which fails on invalid text, and tolerant,
  which writes `U+FFFD` in its place (`Convert.hpp`)
- [ ] Encoding and decoding one code point, the base of the rest (`CodePoint.hpp`)
- [ ] Reading a text file by its byte order mark, UTF-16 and UTF-32 included (`TextFile.hpp`)

Later: the case, normalization and graphemes ("one visible character"), which need the tables of Unicode.

## Encoding

Bytes as text, and back. Strict decoding: invalid text gives `std::nullopt`, never a guess. One allocation,
`constexpr`.

- [ ] `toHex()`, with a separator and upper case on demand, `fromHex()`, and the `_hex` literal checked at compile time
  (`Hex.hpp`)
- [ ] `toBase64()`, `fromBase64()`, in the standard and URL-safe alphabets of RFC 4648 (`Base64.hpp`)
- [ ] `encodeUrl()`, `decodeUrl()`: the percent-encoding of RFC 3986, for one component of a URL; `buildQuery()` and
  `parseQuery()` for `a=1&b=2` (`Url.hpp`)
- [ ] `toBase32()`, `fromBase32()`: the alphabet of RFC 4648, and the one of Crockford for codes typed by people
  (`Base32.hpp`)
- [ ] `hexDump()`: bytes shown as offsets, hexadecimal and text, to debug a file or a protocol (`HexDump.hpp`)

Hexadecimal and Base64 are already specified in #83, planned in String for Crypto: the issue moves here.

Later: parsing a whole URL.

## Uuid

Unique identifiers without a central counter: rows of a database, files, assets, sessions, messages (RFC 9562).

- [ ] `Uuid`: 16 bytes by value, comparable, ordered, usable as a key (`std::hash`) and in `std::format` (`Type.hpp`)
- [ ] `parse()` and `toString()`: the canonical form, `"f81d4fae-7dec-11d0-a765-00a0c91e6bf6"`; `parse()` is `constexpr`,
  and the `_uuid` literal refuses a mistake at compile time
- [ ] `generateV4()`: random (`V4.hpp`)
- [ ] `generateV7()`: ordered by time, so that a database indexes it well. The generator that keeps the order within one
  millisecond is an object of the caller, not a hidden global (`V7.hpp`)

A UUID identifies, it does not protect: for a secret, use the `randomToken()` of Crypto.

Later: v5, computed from a name.

## After 0.6.0

Nothing here is forgotten: each module keeps its details, and its ideas for later, in the roadmap.

- **Unit:** [Parser](ROADMAP.md#parser-070), [Log](ROADMAP.md#log-080), [Crypto](ROADMAP.md#crypto-090),
  [Time](ROADMAP.md#time-0100), and what is left of [System](ROADMAP.md#system-050) and
  [FileSystem](ROADMAP.md#filesystem-050)
- **Fission:** [Reflection](ROADMAP.md#reflection), [Serializer](ROADMAP.md#serializer) (once "Binary"),
  [Plugin](ROADMAP.md#plugin), [Concurrency](ROADMAP.md#concurrency), [Event](ROADMAP.md#event)
- **Pulse:** [Ecs and Tests](ROADMAP.md#300--pulse)
