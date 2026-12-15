# Changelog

All notable changes to NVLib (named NVTools until 0.3.0) are documented in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and the project follows [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added

- The System module: `<NVLib/System/System.hpp>`, the target `NVLib::System`, and `NVLib::System::kOperatingSystem`, `kArchitecture` and `kIsPosix`: the operating system and the processor the code is compiled for, as constants for `if constexpr`, without a macro; Android, Apple's mobile systems and both Windows widths are told apart, and any other platform gives `Unknown`, never a compile error. `NVLib::System::toString()` names them (`"Linux"`, `"x86-64"`).
- `NVLib::System::getEnv()`, `getEnvAs()`, `setEnv()`, `unsetEnv()` and `environment()`, in `<NVLib/System/Environment.hpp>`: the environment variables of the process, read as text or converted to a number or a `bool` (`getEnvAs<int>("PORT")`, through `NVLib::String::parseNumber()` and `parseBool()`), set, removed, and listed sorted by name; a variable set to an empty value is `""`, not `std::nullopt`, and an invalid name (empty, or holding `=` or `'\0'`) gives `std::nullopt` or `false`. Implemented on Linux; not thread-safe, like the C functions beneath. `NVLib::System` is now a compiled library, `libNVLibSystem`, and links `NVLib::String`.
- `NVLib::System::executablePath()` and `executableDirectory()`, in `<NVLib/System/Paths.hpp>`: the absolute path of the running executable, symbolic links resolved, and its folder, to find what is shipped next to a program (`*executableDirectory() / "assets"`) whatever the current folder and `argv[0]`. The path always exists: an executable deleted or replaced since it started gives `std::errc::no_such_file_or_directory`. Implemented on Linux; elsewhere, gives `std::errc::function_not_supported`.
- `NVLib::System::homeDirectory()`, `configDirectory()`, `cacheDirectory()`, `dataDirectory()` and `stateDirectory()`, in `<NVLib/System/Paths.hpp>`: the folders where a program keeps the files of its user (`*configDirectory() / "app" / "settings.json"`), by the XDG Base Directory specification on Linux. They are never created; `std::nullopt` when the user has no home folder, and on the other systems.
- `NVLib::System::cpuCount()`, `availableCpuCount()`, `physicalCoreCount()` and `cpuName()`, in `<NVLib/System/Cpu.hpp>`: the logical CPUs of the machine, those the process may use, its physical cores and the name of its processor. `availableCpuCount()` is the size of a thread pool: it follows the CPU affinity (`taskset`) and the cgroup v2 quota (`docker run --cpus=1.5` gives 2). The two counts of CPUs are never 0; the cores and the name are `std::nullopt` when the system does not tell them. Implemented on Linux; elsewhere, `cpuCount()` works and `availableCpuCount()` gives the same.
- `NVLib::System::totalMemory()`, `availableMemory()`, `processMemory()` and `pageSize()`, in `<NVLib/System/Memory.hpp>`: the RAM of the machine, what programs can still use without swapping, the RAM of the process now and at its peak (`NVLib::System::ProcessMemory`), and the size of a memory page, all in bytes. `totalMemory()` is the RAM of the machine, not the limit of a container. Implemented on Linux; elsewhere, `pageSize()` gives 4096 and the others `std::nullopt`.
- `NVLib::System::osName()`, `osVersion()`, `kernelVersion()`, `machineArchitecture()`, `hostName()`, `userName()` and `uptime()`, in `<NVLib/System/Host.hpp>`: what a program runs on, for a log or a bug report (`"Ubuntu 24.04.1 LTS"`, `"24.04"`, `"6.8.0-49-generic"`). `machineArchitecture()` is the processor of the machine, not the one of the build; `userName()` comes from the password database, not from `$USER`; `uptime()` is a `std::chrono::seconds`, suspend included. Implemented on Linux; elsewhere, `machineArchitecture()` gives `Architecture::Unknown` and the others `std::nullopt`.
- `NVLib::System::isTerminal()`, `terminalSize()` and `supportsColor()`, in `<NVLib/System/Terminal.hpp>`: whether a standard stream (`NVLib::System::StandardStream`) is a terminal and not a file or a pipe, its columns and rows (`NVLib::System::TerminalSize`), and whether to write colors to it. `supportsColor()` follows the user first: never with `NO_COLOR`, always with `FORCE_COLOR` or `CLICOLOR_FORCE`, even into a pipe; otherwise in a terminal, unless `TERM` is `dumb`. Implemented on Linux; elsewhere, no stream is a terminal.
- The FileSystem module: `<NVLib/FileSystem/FileSystem.hpp>`, the target `NVLib::FileSystem` (`libNVLibFileSystem`, which links `NVLib::String`) and the namespace `NVLib::FileSystem`: what `std::filesystem` leaves out, without exceptions. Each failure is a `std::expected<…, std::error_code>` that compares with `std::errc`. Implemented on Linux; elsewhere, every function gives `std::errc::function_not_supported`.
- `NVLib::FileSystem::readFile()`, `readFileBytes()`, `writeFile()`, `appendFile()` and `createFile()`, in `<NVLib/FileSystem/File.hpp>`: a whole file read as a `std::string` or bytes, replaced, appended to, or created without ever replacing one (`std::errc::file_exists`), byte for byte. A file whose size is unknown (`/proc`, a pipe) is read to its end, and `maxSize` refuses a larger file with `file_too_large` (`readFile(path, 1 << 20)`). A file created gets `permissions` minus the umask, `NVLib::FileSystem::kNewFilePermissions` (`0666`) by default, so that a secret is `0600` from its creation; its folder is never created; `createFile()` removes the file it created when the write fails.
- `NVLib::FileSystem::writeFileAtomic()`, in `<NVLib/FileSystem/File.hpp>`: replaces a file with new text or bytes atomically and durably, so that a reader, or the next start after a crash or a power loss, finds the old content or the new one, never a mix; an existing file keeps its permissions, and a failure leaves the old file untouched and no temporary file behind.
- `NVLib::FileSystem::createDirectories()`, `directorySize()` and `clearDirectory()`, in `<NVLib/FileSystem/Directory.hpp>`: a folder and its missing parents created with `permissions` minus the umask (`NVLib::FileSystem::kNewDirectoryPermissions`, `0777`, by default), so that a private folder is never readable by others, an existing folder kept as it is; the total size of the regular files under a folder, without following symbolic links, a file removed meanwhile counting for nothing; and a folder emptied but kept, with its permissions, giving the number of entries removed.
- `NVLib::FileSystem::matchesGlob()` and `glob()`, in `<NVLib/FileSystem/Glob.hpp>`: glob patterns, `*`, `?`, classes `[a-z]` and `[!a-z]`, and `**` for any number of folders. `matchesGlob()` tests a path, `constexpr` and in a time proportional to the two lengths multiplied; `glob(folder, pattern)` gives the entries that match as `std::filesystem::directory_entry`, sorted by path (`glob("assets", "**/*.png")`), lists only the folders the pattern can reach, never enters a symbolic link to a folder, and skips a sub-folder it cannot read.
- `NVLib::FileSystem::FileLock`, in `<NVLib/FileSystem/FileLock.hpp>`: a lock shared by processes through a file (`flock`), exclusive or shared (`NVLib::FileSystem::LockMode`), taken by `lock()`, which waits, or `tryLock()`, which gives `std::errc::operation_would_block` when another holder keeps it; released at the end of its scope, or by the system when the process ends, even by a crash. The lock file is created when missing and never removed; movable, not copyable.
- `NVLib::FileSystem::TemporaryDirectory` and `TemporaryFile`, in `<NVLib/FileSystem/Temporary.hpp>`: a scratch directory or file, unique and private to the user (`0700`, `0600`), created atomically by `create()`, in the temporary folder or the one given, named by designated initializers (`TemporaryFile::create({.folder = output, .prefix = "report-", .suffix = ".json"})`, through `NVLib::FileSystem::TemporaryDirectoryOptions` and `TemporaryFileOptions`), and removed at the end of its scope, a directory with its content and without following symbolic links; movable, not copyable, and `release()` keeps it on disk. `TemporaryFile::persist()` renames the file atomically and durably over its destination, as `writeFileAtomic()` does, for a file written by any means (a stream, another library); on failure, the object keeps the file for another try.
- `NVLib::FileSystem::MappedFile`, in `<NVLib/FileSystem/MappedFile.hpp>`: a file mapped read-only into memory, its bytes viewed in place without a copy through `bytes()` (`std::span<const std::byte>`) and `text()` (`std::string_view`), so that a large file is parsed with views (`NVLib::String::split(mapped->text(), "\n")`). `MappedFile::open()` gives a `std::expected<MappedFile, std::error_code>`; an empty file maps nothing and is valid; movable, not copyable, and unmapped at the end of its scope.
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

[Unreleased]: https://github.com/NetcatRunner/NVLib/compare/v0.4.0...HEAD
[0.4.0]: https://github.com/NetcatRunner/NVLib/compare/v0.3.0...v0.4.0
[0.3.0]: https://github.com/NetcatRunner/NVLib/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/NetcatRunner/NVLib/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/NetcatRunner/NVLib/releases/tag/v0.1.0
