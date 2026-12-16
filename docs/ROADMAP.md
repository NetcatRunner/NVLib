# Roadmap

Where NVLib is going: the stages of the library, the modules of each stage, and what each module will hold. The work
itself lives in the GitHub [milestones](https://github.com/NetcatRunner/NVLib/milestones) and issues, one milestone
per version; this page gives the direction, and changes when a stage is planned in more detail. The version in progress is
detailed in [TODO.md](TODO.md).

## How the versions work

- NVLib grows by named **stages**: **Unit**, **Fission**, **Pulse**, **Reactor**. A stage ends with a major version:
  `1.0.0` completes Unit, `2.0.0` Fission, and so on.
- The modules of a stage arrive in the minor versions before it, **one theme per version**: a large module, or several
  small ones. Unit's modules come in `0.5.0` … `0.10.0` (`0.10.0` follows `0.9.0`), then Fission's in `1.x`. A module is
  finished in its minor version (functions, tests, examples, README), and only grows afterwards.
- [Semantic Versioning](https://semver.org/): before `1.0.0` a minor version may break the API; from `1.0.0` on, only a
  major version does, and the major version that closes a stage carries the breaking changes the stage needed.
- Every module follows the rules of the library: no exceptions, no hidden global state, no third-party type in a public
  header, a library of its own (`NVLib::<Module>`) that a project links and builds alone.

## Released

| Version | Date | What it brought |
|---|---|---|
| 0.1.0 | 2026-12-04 | The String module: split, join, trim, replace, case, comparison, character classes, number parsing |
| 0.2.0 | 2026-12-08 | The Maths module: constants, comparison, scalar and integer helpers, angles, checked arithmetic, statistics, vectors, matrices, a reproducible random number generator |
| 0.3.0 | 2026-12-09 | Advanced 3D maths: boxes, 2D and 3D transforms and projections, quaternions, easing curves, `std::format` support, random distributions |
| 0.4.0 | 2026-12-12 | **NVLib**: NVTools renamed and split into modules, Core, Hash, String and Maths, each a library of its own |
| 0.5.0 | 2026-12-15 | The System module: environment variables, application paths, CPU, memory, host and terminal information. The FileSystem module: whole files, atomic writes, folders, glob patterns, memory-mapped files, locks, temporary files |

## 1.0.0 — Unit (in progress)

The base every project needs: the system it runs on, its building blocks (memory, containers, text encodings), its
command line, its logs, its secrets and its time. With Core, Hash, String and Maths, Unit makes the first complete,
stable NVLib; `1.0.0` freezes its API.

| Version | Module | Milestone |
|---|---|---|
| 0.5.0 | System, FileSystem | `NVLib v0.5.0` |
| 0.6.0 | Foundations: Hash (completed), Utility, Memory, Container, Unicode, Encoding, Uuid | `NVLib v0.6.0` |
| 0.7.0 | Parser | `NVLib v0.7.0` |
| 0.8.0 | Log | `NVLib v0.8.0` |
| 0.9.0 | Crypto | `NVLib v0.9.0` |
| 0.10.0 | Time | `NVLib v0.10.0` |
| 1.0.0 | The stable API of Unit | — |

### System (0.5.0)

Environment variables, application paths, CPU, memory, host and terminal information. Linux first, implemented and
tested by the CI; on another system the functions compile and report `std::errc::function_not_supported` or
`std::nullopt` until that system gets its CI job.

- `kOperatingSystem`, `kArchitecture`: the platform at compile time (`Platform.hpp`, header-only)
- `getEnv()`, `setEnv()`, `unsetEnv()`, `environment()` (`Environment.hpp`)
- `executablePath()`, `executableDirectory()`; `homeDirectory()`, `configDirectory()`, `cacheDirectory()`,
  `dataDirectory()`, `stateDirectory()` (`Paths.hpp`)
- `cpuCount()`, `availableCpuCount()`, `physicalCoreCount()`, `cpuName()` (`Cpu.hpp`)
- `totalMemory()`, `availableMemory()`, `processMemory()`, `pageSize()` (`Memory.hpp`)
- `osName()`, `osVersion()`, `kernelVersion()`, `machineArchitecture()`, `hostName()`, `userName()`, `uptime()`
  (`Host.hpp`)
- `isTerminal()`, `terminalSize()`, `supportsColor()` (`Terminal.hpp`)

Later: launching a process (a real `Process` API, since `system()` and `popen()` are forbidden), signals, the memory
limit of a container. Loading a library goes to Plugin.

### FileSystem (0.5.0)

What `std::filesystem` leaves out, without exceptions: whole files, folders, glob patterns, memory-mapped files, locks
shared by processes, temporary files. Linux first, like System.

- `readFile()`, `readFileBytes()`, `writeFile()`, `appendFile()`, `createFile()` and `writeFileAtomic()` (`File.hpp`)
- `createDirectories()`, `directorySize()`, `clearDirectory()` (`Directory.hpp`)
- `matchesGlob()`, `glob()` (`Glob.hpp`)
- `FileLock` (`FileLock.hpp`)
- `MappedFile` (`MappedFile.hpp`)
- `TemporaryDirectory`, `TemporaryFile` and `persist()` (`Temporary.hpp`)

Later: file watching, `FileWatcher` (inotify).

### Foundations (0.6.0)

Small modules like Hash, each depending only on Core: the building blocks that the next modules, a game engine and everyday
code all need. They complete C++23 without rewriting it.

- **Hash**: `wyhash()`, `crc32()`, `crc32c()`, `hashCombine()`, `StringHash`, beside `fnv1a()` and the `_hash` literal
- **Utility**: typed enum flags (`Flags<E>`), bit operations beside `<bit>`, `BitField`, alignment,
  `StrongType`, `ScopeGuard` and `NVLIB_DEFER`
- **Memory**: `LinearAllocator`, `Arena`, `Pool<T>`, their `std::pmr` resource, and size literals
- **Container**: `StaticVector`, `SmallVector`, `RingBuffer`, `SlotMap` and its generational `Handle`, `SparseSet`,
  `EnumArray`, `LruCache`, `findPtr()` and `findOr()`
- **Unicode**: UTF-8, UTF-16 and UTF-32: validation, conversions, iteration by code point, text files
- **Encoding**: hexadecimal, Base64, Base32 and URL encoding, `hexDump()`
- **Uuid**: generating and parsing UUID v4 and v7

Later: Unicode case, normalization and graphemes, UUID v5.

### Parser (0.7.0)

A modern command-line parser: typed flags, options and positionals, subcommands, generated help, validation,
environment and config-file fallbacks, suggestions and shell completion.

- `String::editDistance()`, `closestMatch()`, for the suggestions (in String, `Distance.hpp`)
- `Parser::Command`: flags, counters and options (`Command.hpp`, `Arguments.hpp`, `ParseError.hpp`)
- Positional arguments and lists
- Generated help and version
- Validation: `choices`, `range`, `map`, `check`, `parseWith`
- Constraints: `conflicts`, `needs`, `exclusive`, `oneOf`, `anyOf`
- Environment variables and `source()`
- `parseKeyValues()` and the config-file fallback (`KeyValues.hpp`)
- Subcommands
- Completion scripts for bash, zsh and fish (`Completion.hpp`)

Later: `@args.txt` response files, the Windows `/flag` syntax, UTF-16 `argv` on Windows (with System's Windows
support), generation from reflection (C++26).

### Log (0.8.0)

A fast, thread-safe logger without global state, with compile-time checked formats, automatic source location,
console, file, rotating, memory and async sinks, text and JSON formats, structured fields and per-logger levels.

- `Level`, `parseLevel()`, `Record` (`Level.hpp`, `Record.hpp`)
- `Logger` and `ISink` (`Logger.hpp`, `Sink.hpp`)
- The `NVLIB_LOG_*` macros, with a compile-time minimum level (`Macros.hpp`)
- `PatternFormatter`, `IFormatter`, `TextSink` (`Formatter.hpp`)
- `ConsoleSink`, `FileSink`, `RotatingFileSink`, `DailyFileSink`
- `RingBufferSink`, `CallbackSink`, `NullSink` (`MemorySinks.hpp`)
- `child()`, `with()` and structured fields (`Field.hpp`)
- `JsonFormatter`
- `AsyncSink`, with its benchmark
- `LevelFilter` (`info,app.net=debug`)

Later: deferred formatting in the style of Quill, syslog/journald and the Windows event log, network sinks,
compression of rotated files, rate limiting ("one message every N"), a crash handler.

### Crypto (0.9.0)

Optional, on libsodium: secure random, SHA-2 and BLAKE2b hashing, HMAC, Argon2id password hashing, authenticated
encryption of data and files, key derivation, Ed25519 signatures and sealed boxes. The first module with a third-party
dependency: it gets its own `NVLIB_BUILD_CRYPTO` option, and libsodium never appears in a public header.
Hexadecimal and Base64 come from Encoding.

- libsodium as an optional dependency, and the module's skeleton
- `BytesView`, `SecretBytes`, `CryptoError`, `equalConstantTime()`, `secureZero()`
- `randomBytes()`, `randomFill()`, `randomUniform()`, `randomToken()`
- `sha256()`, `sha512()`, `blake2b()`, and the incremental `Sha256`, `Sha512`
- `hmacSha256()`, `hmacSha512()` and their constant-time verification
- `hashPassword()`, `verifyPassword()`, `passwordNeedsRehash()`
- `SymmetricKey`, `encrypt()`, `decrypt()`
- `deriveKey()`, `deriveKeyFromPassword()`
- `encryptFile()`, `decryptFile()`
- `SigningKey`, `VerifyKey`, `sign()`, `verify()`
- `KeyPair`, `PublicKey`, `seal()`, `unseal()`

Later: session key exchange (`crypto_kx`), locking secrets in memory (`mlock`), JWT and PASETO (on a JSON module), TOTP
codes (they need HMAC-SHA1), TLS, X.509 and PEM, RSA and ECDSA. SHA-1 and MD5 stay out as hashes: they are broken.

### Time (0.10.0)

Duration helpers, stopwatches, deadlines and profiling timers, duration and ISO 8601 text, local time and calendar
helpers, and game-loop tools: frame clock, fixed timestep, precise sleep, timer queue and rate limiting.

- `toSeconds()`, `fromSeconds()` and the Unix time helpers (`Duration.hpp`)
- `Stopwatch`, `Deadline`, `ManualClock`
- `ScopedTimer`, `DurationStatistics`
- `formatDuration()`, `parseDuration()` (`DurationText.hpp`)
- ISO 8601 and HTTP dates (`DateText.hpp`)
- `utcOffset()`, `toLocalTime()`, `fromLocalTime()` (`LocalTime.hpp`)
- `addMonths()`, `addYears()`, `isoWeek()`, `dayOfYear()` (`Calendar.hpp`)
- `FrameClock`, `FixedTimestep`
- `sleepUntilPrecise()`, `FrameLimiter` (`Sleep.hpp`)
- `TimerQueue`
- `RateLimiter`, `Backoff`

Later: named time zones, cron-like schedules, working days and holidays, non-Gregorian calendars and leap seconds, the
CPU cycle counter (`rdtsc`), the timer resolution of Windows (`timeBeginPeriod`). Timers on a background thread go to
Concurrency.

## 2.0.0 — Fission

The tools of a larger application: describing its types, saving and loading them, extending it at run time, and using
every core of the machine. The modules arrive in the `1.x` minor versions: Concurrency is planned first, in `1.1.0`;
the order of the others is not fixed yet.

### Reflection

A modern, versatile reflection library, both static and dynamic, in the class of
[RTTR](https://github.com/rttrorg/rttr) and [refl-cpp](https://github.com/veselink1/refl-cpp) and of the reflection
of game engines (Unreal Engine's Unreal Header Tool, Bevy's `Reflect`, Unity's serialization and inspector): one
description of a type serves every tool that needs it. Generic, inspired by `RSEngine/Core/Reflect.hpp` without anything
specific to the engine (no `EntityId`, `AssetHandle` or `Vec3` built in).

What it is for:
- **A game engine's ECS** (RSEngine): components described once, then stored, copied, saved and shown by the engine
- **Scripting**: reading and writing fields and calling functions by name, from a script or a console
- **An editor**: a generated inspector or settings menu, with the bounds, tooltips and flags of each field
- **Serialization**: saving and loading any reflected type, in binary or JSON, with versions (with Serializer)
- **RPC and network replication**: calling a function or sending a value by its identifier
- **Tools**: comparing, copying, hashing or printing any reflected value

Static (at compile time, at no cost):
- Describing a struct and its fields (name, type, access), an enum and its values (name ↔ value)
- Declaration by macro (`NVLIB_REFLECT`, `NVLIB_FIELD`) or by a function found through ADL, then C++26 static
  reflection (P2996) when GCC has it
- A compile-time walk over the fields (`forEachField`), with their attributes, for code generated by the compiler
- Attributes: bounds, tooltip, flags (hidden, read-only, not serialized, restart required), and the project's own

Dynamic (at run time, through a registry):
- A `TypeId` stable between two runs, the hash of the name computed at compile time with Hash, since RTTI is forbidden
- `TypeInfo`, `FieldInfo`: the description of a type and its fields, found by identifier or by name
- Operations on an erased type (construct, destroy, copy, move), an object that owns its typed value
  (`TypedObject`) and a reference that does not
- Methods and constructors called by name with erased arguments, for scripting and RPC
- Inheritance: the bases of a type, and casting a reference along them
- A `TypeRegistry` that the application owns (no global registry): find by identifier or name, list everything,
  attach data to a type (the operations of an ECS component, for example)
- Extensible base types: each project registers its own (`Maths::Vector`, its handles, its entity identifiers)
- The versions of a type and the migration of old data

### Serializer

Reading and writing data, binary first, then text through Reflection.

- `BinaryWriter` and `BinaryReader`
- Byte order (endianness)
- Variable-length integers (varint)
- Versioned formats: saves, network packets, assets
- JSON and binary serialization of reflected types

### Plugin

A modern, versatile and practical plugin library: extending an application at run time, and reloading code while it
runs, in the spirit of Unreal Engine's modules and Live Coding, Godot's GDExtension, Qt's plugins and
[cr.h](https://github.com/fungos/cr) for hot reload.

What it is for:
- **Extending an application**: mods, editor tools, importers, renderers or backends shipped as shared libraries
- **Hot reload**: changing gameplay or tool code and seeing it without restarting the application
- **Optional features**: loading a module only when the system or the user asks for it

What it holds:
- Loading and unloading a shared library (`dlopen`, `LoadLibrary`) and finding its symbols, without exceptions
- A plugin interface between the application and its plugins: one entry point with a C ABI, the plugin's name,
  version and the version of the interface it was built against, refused on a mismatch
- The lifecycle of a plugin: load, initialize, shut down, unload, in the order of their dependencies
- Discovery: the plugins of a folder, with their description
- Hot reload: watching a plugin's file (with FileSystem), copying it before loading so that it can be rebuilt, reloading
  it while the application runs, and keeping its state across the reload (with Reflection and Serializer)
- Safety of a reload: a plugin that fails to load or to initialize leaves the previous version running

### Concurrency

Threads, queues and parallel loops, without a global pool or hidden threads; ThreadSanitizer joins the CI with the module.

- The thread's name, identifier and an interruptible `sleepFor()` (`ThisThread.hpp`)
- The thread's affinity and priority
- `Synchronized`, a value and its mutex together
- `BlockingQueue`
- `SpscQueue`, `CachePadded`
- `TripleBuffer`
- `ThreadPool`, `TaskGroup`
- `parallelFor()`, `parallelForChunks()`, `parallelForEach()`
- `TaskQueue`
- `TimerThread`

Later: work stealing and a lock-free MPMC queue if a benchmark asks for them, coroutines (`Task<T>`,
`co_await pool.schedule()`) and the `std::execution` of C++26, `parallelReduce()`, `parallelSort()`, a value per thread
(`PerThread<T>`), real-time priorities (`SCHED_FIFO`), Windows, and `Log::AsyncSink` on `BlockingQueue`.

### Event

Telling other parts of a program that something happened, without depending on them.

- `Signal` and `Slot`
- `EventBus`
- `Delegate`
- Connections that disconnect themselves (RAII)

## 3.0.0 — Pulse

The runtime of an interactive application, built on Fission.

- **Ecs**: an entity-component-system on the `SlotMap` and `SparseSet` of Container, its components described by Reflection.
- **Tests**: the test module (`module:test`).

The contents of Pulse are to be defined.

## 4.0.0 — Reactor

No module planned yet.
