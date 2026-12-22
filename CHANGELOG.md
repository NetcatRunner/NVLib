# Changelog

All notable changes to NVLib (named NVTools until 0.3.0) are documented in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and the project follows [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added

- `NVLib::Hash::fnv1a()` of bytes (`std::span<const std::byte>`), in `<NVLib/Hash/Fnv1a.hpp>`: the same hash as the text of the same content.
- `NVLib::Hash::fnv1a32()` and the `_hash32` literal of `NVLib::Hash::Literals`, in `<NVLib/Hash/Fnv1a.hpp>`: the 32-bit FNV-1a hash, for the formats with 32-bit identifiers.
- `NVLib::Hash::Fnv1a`, in `<NVLib/Hash/Fnv1a.hpp>`: the hash of data that arrives in pieces, without joining them (`Fnv1a().update(folder).update("/").update(name).value()`).
- `NVLib::Hash::wyhash()`, in `<NVLib/Hash/Wyhash.hpp>`: a fast 64-bit hash of text or bytes, for files, long keys and large tables, with an optional seed (`wyhash(url, Seed{42})`). It is wyhash final version 4.3, the same value on every platform, at compile time and at run time, so it can be stored.
- `NVLib::Hash::crc32()` and `crc32c()`, in `<NVLib/Hash/Crc32.hpp>`: the checksums of text or bytes, to detect a corrupted file or packet; `crc32()` is the one of ZIP, gzip, PNG and Ethernet, `crc32c()` the one of iSCSI, ext4 and Btrfs.
- `NVLib::Hash::Crc32` and `Crc32c`, in `<NVLib/Hash/Crc32.hpp>`: the same checksums of data that arrives in pieces, such as a large file read block by block (`Crc32().update(header).update(payload).value()`).
- `NVLib::Hash::hashCombine()` and `mix()`, in `<NVLib/Hash/Combine.hpp>`: one hash from two, where the order counts, and an integer with its bits spread (SplitMix64). The same value on every platform, so it can be stored.
- `NVLib::Hash::hashValues()` and `hashRange()`, in `<NVLib/Hash/Combine.hpp>`: the hash of several values or of a range, through their `std::hash` (the `Hashable` concept), to write the `std::hash` of a type in one line (`hashValues(tile.x, tile.y)`).
- `NVLib::Hash::StringHash`, in `<NVLib/Hash/StringHash.hpp>`: looks up a `std::string_view` or a literal in a `std::unordered_map` or a `std::unordered_set` of `std::string` without allocating (`std::unordered_map<std::string, T, StringHash, std::equal_to<>>`).
- The Utility module, `NVLib::Utility`: typed flags, bit manipulation, packed bit fields, alignment, strong types and scope guards. Header-only.
- `NVLib::Utility::Flags`, in `<NVLib/Utility/Flags.hpp>`: a typed set of flags over an `enum class`, as small as the enum (`has()`, `hasAny()`, `set()`, `clear()`, `toggle()`, `raw()`). `NVLIB_ENABLE_FLAGS(Permission)` gives the enum its operators: `Permission::Read | Permission::Write`.
- `NVLib::Utility::hasBit()`, `setBit()`, `clearBit()` and `toggleBit()`, in `<NVLib/Utility/Bits.hpp>`: one bit of an unsigned integer, by its index.
- `NVLib::Utility::extractBits()`, `insertBits()` and `lowBits()`, in `<NVLib/Utility/Bits.hpp>`: a range of bits inside an integer (`extractBits(header, {.offset = 28, .count = 4})`), without the shifts that are undefined behaviour.
- `NVLib::Utility::setBits()`, in `<NVLib/Utility/Bits.hpp>`: the indexes of the set bits of an integer, as a range that visits only those.
- `NVLib::Utility::BitField`, in `<NVLib/Utility/BitField.hpp>`: a named bit field packed in an integer, read with `get()` and written with `with()`, with the same layout on every compiler: sort keys, identifiers, packed messages.
- `NVLib::Utility::alignUp()`, `alignDown()`, `paddingTo()` and `isAligned()`, in `<NVLib/Utility/Align.hpp>`: a size, an offset or an address rounded to a power of two (`alignUp(sizeof(Uniforms), 256)`), with the alignment in the type of the value, so a 64-bit offset keeps its high bits.
- `NVLib::Utility::StrongType`, in `<NVLib/Utility/StrongType.hpp>`: a `T` with a type of its own, at no cost (`using UserId = StrongType<std::uint64_t, struct UserTag>`): nothing converts implicitly, it compares and orders like `T`, and it is a key of `std::map` and `std::unordered_map`.
- `NVLib::Utility::ScopeGuard` and `NVLIB_DEFER`, in `<NVLib/Utility/ScopeGuard.hpp>`: a function run at the end of the scope, whatever the `return` taken, unless `release()` was called (`ScopeGuard removeRow{[&] { table.remove(row); }}`), and `NVLIB_DEFER { SDL_DestroyWindow(window); };` for a cleanup that always runs. Without allocation.
- The Memory module, `NVLib::Memory`: allocators for code that cannot afford the general one. Header-only.
- `NVLib::Memory::LinearAllocator`, in `<NVLib/Memory/LinearAllocator.hpp>`: allocations in the caller's buffer, without touching the heap (`scratch.createArray<float>(512)`), at any alignment, freed all at once with `reset()` or back to a marker with `rewind()`. A request that does not fit returns `nullptr` or `std::nullopt` and changes nothing; `create()` and `createArray()` accept only types without a destructor (`ArenaObject`). Under AddressSanitizer, reading a freed object stops the program.
- `NVLib::Memory::Arena` and `NVLib::Memory::ArenaScope`, in `<NVLib/Memory/Arena.hpp>`: memory freed all at once, in blocks that grow and that `reset()` keeps, so a frame that does the same work allocates nothing after the first (`frame.createArray<DrawCall>(count)`, `frame.copy(name)`). `rewind()` goes back to a marker, `ArenaScope` frees the temporary memory of a scope, `release()` gives the blocks back. It never returns `nullptr`: a system without memory is `std::bad_alloc`. Under AddressSanitizer, reading a freed object stops the program.
- `NVLib::Memory::ArenaObject`, in `<NVLib/Memory/ArenaObject.hpp>`: the types whose destructor does nothing, the only ones that `create()` and `createArray()` of the arenas accept (`static_assert(Memory::ArenaObject<Particle>)`).
- `NVLib::Memory::Literals`, in `<NVLib/Memory/Literals.hpp>`: the sizes `64_KiB`, `4_MiB` and `1_GiB`, in powers of two, as `std::size_t`; a size that does not fit does not compile.
- `NVLib::Memory::Pool`, in `<NVLib/Memory/Pool.hpp>`: objects of one type created and destroyed in any order, in constant time, at addresses that never move (`connections.create(socket)`, `connections.destroy(client)`); a destroyed object leaves its slot to the next, and the pool grows by chunks, or once with `reserve()`. Any type, with its destructor and its alignment; `makeUnique()` returns a `std::unique_ptr` that gives the object back. A pool destroyed with living objects is an `assert`. Under AddressSanitizer, using a destroyed object stops the program.
- `NVLib::Memory::ArenaResource` and `NVLib::Memory::LinearResource`, in `<NVLib/Memory/Resource.hpp>`: the `std::pmr::memory_resource` of an `Arena` and of a `LinearAllocator`, so the standard containers and their elements allocate in them (`std::pmr::vector<Enemy*> nearby{&resource}`). `deallocate()` gives nothing back; a full `LinearResource` asks its upstream, which gets back exactly what it gave, and by default the standard library throws `std::bad_alloc`. A resource is equal only to itself, so a container moved to another arena copies its elements. Under AddressSanitizer, reading deallocated memory stops the program.
- The Encoding module, `NVLib::Encoding`: bytes as text and back, decoded strictly, `constexpr`, without locale. Header-only.
- `NVLib::Encoding::toHex()`, `fromHex()` and `fromHexArray()`, in `<NVLib/Encoding/Hex.hpp>`: bytes as hexadecimal text and back, for digests, keys and logs. `HexOptions` adds upper case and a separator (`toHex(mac, {.uppercase = true, .separator = ":"})` gives `00:1A:2B:3C:4D:5E`); `fromHexArray<16>(key)` decodes a fixed size without allocating. Decoding accepts either case; anything else is `std::nullopt`.
- The `_hex` literal of `NVLib::Encoding::Literals`, in `<NVLib/Encoding/Hex.hpp>`: bytes decoded at compile time, as a `std::array<std::byte, N>` (`"89504e470d0a1a0a"_hex`), for file signatures and test vectors; a wrong literal does not compile.
- `NVLib::Encoding::toBase64()` and `fromBase64()`, in `<NVLib/Encoding/Base64.hpp>`: the Base64 of RFC 4648, in the standard alphabet with padding or the URL-safe one without (`Base64Alphabet::Url`), for JSON, HTTP headers and tokens. Decoding is strict: the other alphabet, whitespace, a wrong padding or non-zero trailing bits (`"Zh=="`) give `std::nullopt`. Not constant-time: not for secrets.
- `NVLib::Encoding::encodeUrl()` and `decodeUrl()`, in `<NVLib/Encoding/Url.hpp>`: the percent-encoding of RFC 3986, for a name, a value or a path segment (`encodeUrl("rock & roll")` gives `rock%20%26%20roll`), or the one of HTML forms, where a space is `+` (`UrlEncoding::Form`). Decoding accepts either case; a `%` without two hexadecimal digits is `std::nullopt`.
- `NVLib::Encoding::buildQuery()` and `parseQuery()`, in `<NVLib/Encoding/Url.hpp>`: the query of a URL from its `QueryParameter`s, and back (`q=rock+%26+roll&page=2`), with their order and the repeated names. `parseQuery()` splits before it decodes, so a `&` in a value stays in it, and one invalid part refuses the whole.
- `NVLib::Encoding::toBase32()` and `fromBase32()`, in `<NVLib/Encoding/Base32.hpp>`: the Base32 of RFC 4648 with padding, for two-factor secrets, or the alphabet of Crockford without (`Base32Alphabet::Crockford`), for codes typed by people (`7EDC-M1TY`). Both are written in upper case and read in either case; Crockford reads `I` and `L` as `1` and `O` as `0`, and skips hyphens. Otherwise strict: another character, an impossible length or non-zero trailing bits give `std::nullopt`. Not constant-time.
- `NVLib::Encoding::hexDump()`, in `<NVLib/Encoding/HexDump.hpp>`: bytes as offsets, hexadecimal and text side by side, in the layout of `hexdump -C`, to read a packet or a file format. `HexDumpOptions` sets the bytes per line, the offset of the first byte and the number of bytes shown, 4096 by default: beyond, the last line says how many are left (`... 1234 more bytes`). Every line is written, even repeated, so two dumps compare line by line.
- The Uuid module, `NVLib::Uuid`: unique identifiers of 16 bytes, by RFC 9562.
- `NVLib::Uuid::Uuid`, in `<NVLib/Uuid/Type.hpp>`: an identifier passed by value, compared and ordered like its text, and a key of `std::map` and `std::unordered_map` (`bytes()`, `isNil()`, `version()`). It holds any value, whatever its version, the nil one by default.
- `NVLib::Uuid::parse()` and `toString()`, in `<NVLib/Uuid/Type.hpp>`: the canonical text of an identifier (`f81d4fae-7dec-11d0-a765-00a0c91e6bf6`), and back. Reading accepts either case and does not allocate; anything else, such as braces, `urn:uuid:` or a missing hyphen, is `std::nullopt`.
- The `_uuid` literal of `NVLib::Uuid::Literals`, in `<NVLib/Uuid/Type.hpp>`: an identifier read at compile time, for the types of assets, plugins and tests; a wrong literal does not compile.
- `std::format` and `std::print` for `NVLib::Uuid::Uuid`, in `<NVLib/Uuid/Format.hpp>`: without allocating, with the format spec of a string (`{:>40}`).
- `NVLib::Uuid::generateV4()`, in `<NVLib/Uuid/V4.hpp>`: a random identifier (version 4), from the randomness of the system at each call, without hidden state; or from a generator of the caller, `generateV4(generator)`, faster in large numbers and with the same identifiers on every machine for the same seed. The `RandomWords` concept refuses a generator that does not give full words of 32 or 64 bits, such as `std::minstd_rand`.
- `NVLib::Uuid::generateV7()`, in `<NVLib/Uuid/V7.hpp>`: an identifier that starts with its date (version 7), so that new rows go to the end of the index of a database; of now, or of a `Timestamp`, `generateV7(row.date)`.
- `NVLib::Uuid::V7Generator`, in `<NVLib/Uuid/V7.hpp>`: version 7 identifiers that strictly increase, even within one millisecond or when the clock goes back (`ids.next()`), by the counter of RFC 9562 §6.2. The caller owns it, one per thread or per table: no global state, no lock.
- `NVLib::Uuid::timestamp()`, in `<NVLib/Uuid/V7.hpp>`: the date of a version 7 identifier, at compile time or at run time; `std::nullopt` for another version.
- The Unicode module, `NVLib::Unicode`: text in UTF-8, by code point, read strictly, `constexpr`, without locale. Header-only.
- `NVLib::Unicode::decodeUtf8()`, in `<NVLib/Unicode/CodePoint.hpp>`: the first code point of a text and its number of bytes (`DecodedCodePoint`), to walk over it. Strict, as RFC 3629: an overlong form (`C0 AF` for `/`), a surrogate, a value beyond `U+10FFFF`, a continuation byte alone or a cut sequence is `std::nullopt`, and nothing is read past the end.
- `NVLib::Unicode::appendUtf8()` and `toUtf8()`, in `<NVLib/Unicode/CodePoint.hpp>`: a code point in UTF-8, at the end of a string (`appendUtf8(result, 0x00E9)`) or as a new one, without allocating; `false` or `std::nullopt` for a surrogate or a value beyond `U+10FFFF`.
- `NVLib::Unicode::isScalarValue()`, `utf8Size()` and `kReplacementCharacter`, in `<NVLib/Unicode/CodePoint.hpp>`: whether text may contain a code point, its number of bytes in UTF-8, and `U+FFFD`, what replaces an invalid sequence.

## [0.5.0] - 2026-12-15

Two new modules, System and FileSystem: the system a program runs on, and what `std::filesystem` leaves out.

### Added

- The System module, `NVLib::System`: what a program needs to know about the system it runs on. Implemented on Linux; elsewhere, it compiles and answers that the value is unknown.
- `NVLib::System::kOperatingSystem`, `kArchitecture` and `kIsPosix`, in `<NVLib/System/Platform.hpp>`: the platform of the build, as constants for `if constexpr`; `NVLib::System::toString()` names them.
- `NVLib::System::getEnv()`, `getEnvAs()`, `setEnv()`, `unsetEnv()` and `environment()`, in `<NVLib/System/Environment.hpp>`: the environment variables, read as text, a number or a `bool` (`getEnvAs<int>("PORT")`), set, removed and listed.
- `NVLib::System::executablePath()` and `executableDirectory()`, in `<NVLib/System/Paths.hpp>`: the running executable, symbolic links resolved, and its folder, to find what is shipped with a program.
- `NVLib::System::homeDirectory()`, `configDirectory()`, `cacheDirectory()`, `dataDirectory()` and `stateDirectory()`, in `<NVLib/System/Paths.hpp>`: the folders of the user, by the XDG Base Directory specification.
- `NVLib::System::cpuCount()`, `availableCpuCount()`, `physicalCoreCount()` and `cpuName()`, in `<NVLib/System/Cpu.hpp>`: the processor; `availableCpuCount()`, the size of a thread pool, follows the CPU affinity and the cgroup v2 quota of a container.
- `NVLib::System::totalMemory()`, `availableMemory()`, `processMemory()` and `pageSize()`, in `<NVLib/System/Memory.hpp>`: the memory of the machine, and of the process now and at its peak, in bytes.
- `NVLib::System::osName()`, `osVersion()`, `kernelVersion()`, `machineArchitecture()`, `hostName()`, `userName()` and `uptime()`, in `<NVLib/System/Host.hpp>`: what a program runs on, for a log or a bug report.
- `NVLib::System::isTerminal()`, `terminalSize()` and `supportsColor()`, in `<NVLib/System/Terminal.hpp>`: whether a standard stream is a terminal, its size, and whether to write colors to it (`NO_COLOR`, `FORCE_COLOR`, `CLICOLOR_FORCE`, `TERM`).
- The FileSystem module, `NVLib::FileSystem`: what `std::filesystem` leaves out, without exceptions. A failure is a `std::error_code` that compares with `std::errc`. Implemented on Linux; elsewhere, what needs the system gives `std::errc::function_not_supported`.
- `NVLib::FileSystem::readFile()`, `readFileBytes()`, `writeFile()`, `appendFile()` and `createFile()`, in `<NVLib/FileSystem/File.hpp>`: a whole file in one call, as text or bytes, with an optional size limit to read it and permissions to create it.
- `NVLib::FileSystem::writeFileAtomic()`, in `<NVLib/FileSystem/File.hpp>`: replaces a file atomically and durably: after a crash, it holds the old content or the new one, never a mix.
- `NVLib::FileSystem::createDirectories()`, `directorySize()` and `clearDirectory()`, in `<NVLib/FileSystem/Directory.hpp>`: folders created with their permissions from the start, measured, and emptied.
- `NVLib::FileSystem::matchesGlob()` and `glob()`, in `<NVLib/FileSystem/Glob.hpp>`: glob patterns, with `**` for any number of folders; `matchesGlob()` is `constexpr`.
- `NVLib::FileSystem::FileLock`, in `<NVLib/FileSystem/FileLock.hpp>`: a lock shared by processes through a file, exclusive or shared, released even after a crash.
- `NVLib::FileSystem::TemporaryDirectory` and `TemporaryFile`, in `<NVLib/FileSystem/Temporary.hpp>`: unique and private, removed at the end of their scope; `TemporaryFile::persist()` moves a finished file atomically over its destination.
- `NVLib::FileSystem::MappedFile`, in `<NVLib/FileSystem/MappedFile.hpp>`: a file mapped read-only into memory, viewed as bytes or text without a copy.
- A `README.md` per module: its role, target, dependencies, headers and an example.

## [0.4.0] - 2026-12-12

NVTools becomes NVLib, a library of modules: Core, Hash, String and Maths, each a library of its own that a project links and builds alone.

### Changed

- **Breaking:** NVTools is renamed NVLib: the namespace `NVTools` becomes `NVLib`, the headers `<NVTools/…>` become `<NVLib/…>`, the macros and CMake options `NVTOOLS_…` become `NVLIB_…`, and the CMake package and the repository are `NVLib` (`NetcatRunner/NVLib`).
- **Breaking:** NVLib is split into modules, each a library of its own with its CMake target: `NVLib::Core` (the version), `NVLib::Hash` (header-only), `NVLib::String` and `NVLib::Maths`; a module brings its dependencies with it (`NVLib::String` links `NVLib::Hash` and `NVLib::Core`), and `NVLib::NVLib` links every module. The libraries are `libNVLibCore`, `libNVLibString` and `libNVLibMaths`, instead of `libNVTools`.
- **Breaking:** the headers move with their module: `<NVTools/Version.hpp>` is `<NVLib/Core/Version.hpp>`, `<NVTools/NVTools.hpp>` is `<NVLib/NVLib.hpp>`, and `<NVTools/String/Hash.hpp>` is `<NVLib/Hash/Fnv1a.hpp>`; `<NVLib/String/String.hpp>` no longer includes the hash.
- **Breaking:** `NVTools::String::hash()` and the `_hash` literal of `NVTools::String::Literals` are `NVLib::Hash::fnv1a()` and the `_hash` literal of `NVLib::Hash::Literals`, in the Hash module; the values are unchanged.
- **Breaking:** one export macro per compiled module, `NVLIB_CORE_API`, `NVLIB_STRING_API` and `NVLIB_MATHS_API`, in the generated `<NVLib/<Module>/Export.hpp>`, instead of `NVTOOLS_API` and `<NVTools/Export.hpp>`.
- Before 1.0, the soname of a shared library carries the minor version (`libNVLibString.so.0.4`, instead of `libNVTools.so.0`) and `find_package(NVLib 0.4)` accepts 0.4.x only (`SameMinorVersion`, instead of `SameMajorVersion`), since a minor version may break the API and the ABI.

### Added

- The Hash module: `<NVLib/Hash/Hash.hpp>`, the target `NVLib::Hash`, and `NVLib::Hash::fnv1a()`, the 64-bit FNV-1a hash of a string.
- Components of the CMake package, one per module: `find_package(NVLib CONFIG REQUIRED COMPONENTS String)` loads String with its dependencies; a component that is not installed fails the call, which names it and the installation; without components, every installed module and `NVLib::NVLib` are loaded.
- The header of each module, `<NVLib/<Module>/<Module>.hpp>`, and `<NVLib/NVLib.hpp>`, which includes every module.

## [0.3.0] - 2026-12-09

Advanced 3D maths: axis-aligned boxes, 2D and 3D transforms and projections, quaternions, easing curves, `std::format` support for the Maths types and random distributions.

### Added

- `NVTools::Maths::Box`, an axis-aligned box of `min` and `max` corners (a rectangle in 2D), with `Box2f` … `Box3i` and `Box::empty()`, and `isEmpty()`, `size()`, `center()`, `contains()` (a point or a box), `intersects()`, `intersection()`, `merged()`, `expanded()` and `boundingBox()` of any range of points; closed bounds, so touching boxes intersect; `constexpr`, an empty box contains and intersects nothing.
- `NVTools::Maths::translation()`, `scaling()`, `shearing()` with `NVTools::Maths::Shear`, `rotation()` (2D, and 3D around any axis), `rotationX()`, `rotationY()`, `rotationZ()`, `lookAt()`, `perspective()` and `orthographic()` with `NVTools::Maths::Perspective`, `Orthographic` and `ClipDepth`, `transformPoint()` and `transformDirection()`: the homogeneous transform matrices of 2D and 3D graphics, with written conventions (right-handed, column vectors, radians) and both clip depth ranges (OpenGL, and Vulkan/Direct3D/Metal); invalid parameters give `std::nullopt`.
- `NVTools::Maths::Quaternion`, with `Quaternionf` and `Quaterniond`, for 3D rotations: `fromAxisAngle()`, the composition `a * b`, `-q`, `conjugate()`, `dot()`, `lengthSquared()`, `length()`, `normalized()`, `inverse()`, `rotate()`, `toMatrix()`, `rotation()` (a 4×4 matrix), `slerp()` by the shortest path, `approxEqual()` and `sameRotation()`, for which `q` and `-q` are the same rotation; degenerate inputs give `std::nullopt`.
- `NVTools::Maths::ease()` and `NVTools::Maths::Easing`, the 28 standard easing curves of animations (Linear, then In, Out and InOut of Quad, Cubic, Quart, Sine, Expo, Circ, Back, Elastic and Bounce): the time is clamped to [0, 1], every curve gives exactly 0 at 0 and 1 at 1, and NaN gives NaN.
- `std::format` and `std::print` support for `NVTools::Maths::Vector`, `Matrix`, `Box` and `Quaternion`, in `<NVTools/Maths/Format.hpp>`: `(1, 2, 3)`, `[[1, 2], [3, 4]]`, `[(0, 0), (1, 1)]` and `(w, x, y, z)`, with the format spec of an element applied to each one (`std::format("{:.2f}", Vector2d{1, 2})` is `(1.00, 2.00)`); `char` only.
- The distributions of `NVTools::Maths::Random`: `normal()` (Marsaglia's polar method, no cached value), `weightedIndex()` (`std::nullopt` for no weight, a negative or non-finite weight, or a total of 0; a weight of 0 is never chosen), `onUnitCircle()`, `insideUnitCircle()`, `onUnitSphere()`, `insideUnitSphere()` and `rotation()`, uniform over the directions, the disc, the ball and the rotations; reproducible like the rest of `Random`, with only `std::sqrt` and, for `normal()`, `std::log`.

## [0.2.0] - 2026-12-08

The Maths module: constants, comparison, scalar and integer helpers, angles, checked arithmetic, statistics, vectors, matrices and a reproducible random number generator.

### Added

- The `Maths` module: `<NVTools/Maths/Maths.hpp>`, also included by `<NVTools/NVTools.hpp>`.
- `NVTools::Maths::kPi`, `kTau`, `kHalfPi`, `kQuarterPi`, `kInvPi`, `kRadiansPerDegree`, `kDegreesPerRadian`, `kE`, `kSqrt2`, `kSqrt3`, `kLn2`, `kLn10` and `kGoldenRatio`: mathematical constants for `float`, `double` and `long double`, `constexpr` and correctly rounded, including the ones `std::numbers` lacks.
- `NVTools::Maths::Integer` and `NVTools::Maths::Arithmetic`: the concepts of an integer type, and of an integer or floating-point type, without `bool`.
- `NVTools::Maths::approxEqual()` and `isApproxZero()`: compare floating-point numbers within a tolerance, absolute near zero and relative beyond 1, with `kDefaultTolerance` (`1e-5` for `float`, `1e-9` otherwise); `constexpr`, NaN and infinities handled.
- `NVTools::Maths::sign()`, `ceilDiv()`, `floorDiv()`, `wrap()`, `inverseLerp()`, `remap()` with `NVTools::Maths::Interval`, and `smoothStep()`: the sign of a number, integer division rounded up or down, the Euclidean modulo (integer and floating-point), mapping a value between ranges, and the smooth step; correct with negative numbers, `constexpr` except the floating-point `wrap()`.
- `NVTools::Maths::toRadians()`, `toDegrees()`, `wrapAngle()`, `wrapDegrees()` and `angleDifference()`: convert angles between degrees and radians, wrap them exactly into `[-π, π)` or `[-180, 180)`, and give the shortest signed turn from one angle to another, correct across the ±180° boundary.
- `NVTools::Maths::checkedAdd()`, `checkedSub()`, `checkedMul()`, `checkedDiv()`, `saturatingAdd()`, `saturatingSub()`, `saturatingMul()` and `narrow()`: integer arithmetic that gives `std::nullopt` or clamps to the limits on overflow, and integer conversions that give `std::nullopt` instead of truncating; portable, `constexpr`, without undefined behaviour.
- `NVTools::Maths::isPrime()`, `isqrt()`, `ipow()`, `factorial()` and `binomial()`: primality by trial division, the exact integer square root, and powers, factorials and binomial coefficients that give `std::nullopt` instead of overflowing; `constexpr`, never through `double`.
- `NVTools::Maths::mean()`, `variance()`, `sampleVariance()`, `standardDeviation()`, `sampleStandardDeviation()`, `median()`, `quantile()` and `minMax()` with `NVTools::Maths::MinMax`, and the `ArithmeticRange` concept: statistics over any range of numbers, views included; `std::nullopt` for an empty range, Welford's stable one-pass variance, an O(n) median and quantile.
- `NVTools::Maths::Vector`, a fixed-size vector of N components, `constexpr` and trivially copyable, with `Vector2f` … `Vector4u`, its operators component by component, `dot()`, `cross()` (3D, and the 2D turn), `perpendicular()`, `lengthSquared()`, `distanceSquared()`, `length()`, `distance()`, `normalized()`, `angle()`, `project()`, `reflect()`, `lerp()`, `min()`, `max()`, `vectorCast()` and `approxEqual()`; `normalized()` gives `std::nullopt` for a zero or non-finite vector and stays exact for huge and tiny ones.
- `NVTools::Maths::Matrix`, a fixed-size matrix of R×C values stored row by row, `constexpr` and trivially copyable, with `Matrix2f` … `Matrix4i`, `identity()`, `diagonal()`, `filled()`, `m[row, col]`, its operators value by value, the matrix product and the product with a column vector (incompatible sizes do not compile), `transposed()`, `trace()`, `row()`, `column()`, `matrixCast()` and `approxEqual()`.
- `NVTools::Maths::determinant()`, `inverse()` and `solve()`: the determinant (closed formulas up to 3×3), the inverse and the solution of `A·x = b` by Gaussian elimination with partial pivoting, `constexpr`; a singular or non-finite matrix gives `std::nullopt`, never infinities or NaN.
- `NVTools::Maths::Random`: a seeded random number generator whose sequences are the same on every platform (`std::mt19937_64` and NVTools's own distributions), with `fromEntropy()`, `next()`, `uniform()` (unbiased integers on any range, floating-point numbers in `[min, max)`), `chance()`, `shuffle()` and `pick()`; not thread-safe, not cryptographic.

## [0.1.0] - 2026-12-04

The first release: the String module.

### Added

- `NVTools::String::hash()`: the 64-bit FNV-1a hash of a string, `constexpr` and the same on every platform; and the `"..."_hash` literal of `NVTools::String::Literals`, to `switch` on strings.
- `NVTools::String::toLower()` and `toUpper()` for a `std::string`, in place, and `toLowerCopy()` and `toUpperCopy()`: convert the case of the ASCII letters, keeping every other byte.
- `NVTools::String::parseNumber<T>()` and `parseBool()`: parse a number (any base for integers, `constexpr`) or a boolean (`true`/`yes`/`on`/`1`…) into a `std::optional`, without exceptions and without the locale.
- `NVTools::String::contains()`, `equalsIgnoreCase()`, `startsWithIgnoreCase()`, `endsWithIgnoreCase()`, `findIgnoreCase()`, `containsIgnoreCase()` and `compareIgnoreCase()`: search and compare, ignoring the case of ASCII letters; `constexpr`, and `compareIgnoreCase()` returns a `std::weak_ordering`.
- `NVTools::String::isSpace()`, `isDigit()`, `isUpper()`, `isLower()`, `isAlpha()`, `isAlnum()`, `isHexDigit()`, `toLower()` and `toUpper()` for a `char`: ASCII only, locale-independent and `constexpr`, unlike `<cctype>`.
- `NVTools::String::replaceAll()`, `replaceAllCopy()` and `replaceFirst()`: replace every occurrence, or the first one, of a substring, in place or into a copy.
- `NVTools::String::trim()`, `ltrim()` and `rtrim()`: remove whitespace, or other characters, from the ends of a string in place; with `...View()` variants that return a view without copying, and `...Copy()` variants that return a new string.
- `NVTools::String::split()`: splits a string on a set of delimiter characters into views, without copies; empty parts are skipped.
- `NVTools::String::splitString()`: the same split, into strings.
- `NVTools::String::splitQuoted()`: splits into strings, keeping the delimiters inside quotes and removing the quotes.
- `NVTools::String::join()`: joins strings or numbers of any range with a separator.
- `NVTools::String::joinString()`: joins a `std::vector<std::string>`, with or without a one-character delimiter.
- `NVTools::versionMajor()`, `versionMinor()`, `versionPatch()`, `versionString()` and `buildDescription()`.
- Static or shared build (`BUILD_SHARED_LIBS`), install rules and the `find_package(NVTools)` CMake package.
- CMake presets (`debug`, `release`, `shared`, `asan`, `tsan`), GoogleTest unit tests and the GitHub CI.

[Unreleased]: https://github.com/NetcatRunner/NVLib/compare/v0.5.0...HEAD
[0.5.0]: https://github.com/NetcatRunner/NVLib/compare/v0.4.0...v0.5.0
[0.4.0]: https://github.com/NetcatRunner/NVLib/compare/v0.3.0...v0.4.0
[0.3.0]: https://github.com/NetcatRunner/NVLib/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/NetcatRunner/NVLib/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/NetcatRunner/NVLib/releases/tag/v0.1.0
