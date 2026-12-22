<div align="center">
  <h1>🛠️ NVLib</h1>
  <p><em>The versatile C++23 library, in modules</em></p>

  <p>
    Reusable, well-tested building blocks for any modern C++ project: take the whole library, or only the modules you need.
    <br />
    <a href="#-modules"><strong>Modules</strong></a>
    ·
    <a href="CHANGELOG.md"><strong>Changelog</strong></a>
    ·
    <a href="https://github.com/NetcatRunner/NVLib/issues">Report a Bug</a>
  </p>

  <img src="https://img.shields.io/badge/C%2B%2B-23-00599C?style=flat-square&logo=c%2B%2B&logoColor=white" alt="C++23">
  <img src="https://img.shields.io/badge/CMake-3.28%2B-064F8C?style=flat-square&logo=cmake&logoColor=white" alt="CMake 3.28+">
  <img src="https://img.shields.io/badge/Platform-Linux-lightgrey?style=flat-square" alt="Supported Platforms">
  <br>
  <img src="https://img.shields.io/github/v/release/NetcatRunner/NVLib?style=flat-square&logo=github&color=blue" alt="Latest Release">
  <img src="https://img.shields.io/github/license/NetcatRunner/NVLib?style=flat-square" alt="License: MIT">
  <a href="https://github.com/NetcatRunner/NVLib/actions/workflows/ci.yml"><img src="https://github.com/NetcatRunner/NVLib/actions/workflows/ci.yml/badge.svg" alt="Build Status"></a>
</div>

---

## 📖 Table of Contents

  - [About the Project](#-about)
  - [Modules](#-modules)
  - [Getting Started](#-getting-started)
  - [Usage Example](#-usage-example)
  - [Community & Contributing](#-community--contributing)
  - [License](#-license)

---

## 🚀 About

**NVLib** is a versatile C++23 library, made of independent modules.

Born from the need to stop rewriting the same boilerplate code across different applications, NVLib provides reusable C++ utilities designed to make everyday development faster, safer, and more efficient. Every module is a library of its own, with its own CMake target: a project links only what it uses, and builds only that. Every module is unit-tested, built without warnings and checked with sanitizers, and works as a static or a shared library.

## 🧰 Modules

| Module | Target | Depends on | Highlights |
|---|---|---|---|
| ⚙️ [Core](modules/Core/README.md) | `NVLib::Core` | | The base of every module: version of the headers and of the binary, build description |
| #️⃣ [Hash](modules/Hash/README.md) | `NVLib::Hash` | Core | FNV-1a hashing of text and bytes, at compile time or at run time, in 64 or 32 bits, at once or in pieces, and wyhash, fast on large data; CRC-32 and CRC-32C checksums; one hash from several fields, for the key of a table; lookups in a table of strings without allocating; the `_hash` literal to `switch` on strings; header-only |
| 🔤 [String](modules/String/README.md) | `NVLib::String` | Core, Hash | ASCII character checks and case conversion, case-insensitive search and comparison, parse numbers and booleans, join strings and numbers, split on delimiters (views, strings or quote-aware), trim whitespace or any characters, replace substrings |
| 🧮 [Maths](modules/Maths/README.md) | `NVLib::Maths` | Core | Mathematical constants, approximate comparison, scalar helpers, angles, checked and saturating integer arithmetic, integer functions, statistics, fixed-size vectors and matrices, 2D and 3D transforms and projections, quaternions, axis-aligned boxes, easing curves, a reproducible random number generator, `std::format` support |
| 🖥️ [System](modules/System/README.md) | `NVLib::System` | Core, String | Platform of the build, environment variables, path of the executable, folders of the user, CPU, memory, host and terminal information |
| 🗂️ [FileSystem](modules/FileSystem/README.md) | `NVLib::FileSystem` | Core, String | Whole files in one call, atomic writes, folders, glob patterns, memory-mapped files, locks shared by processes, temporary directories and files |
| 🧩 [Utility](modules/Utility/README.md) | `NVLib::Utility` | Core | Typed flags over an `enum class`, bit manipulation, named bit fields packed in one integer, alignment, strong types, scope guards; header-only |
| 🧠 [Memory](modules/Memory/README.md) | `NVLib::Memory` | Core | Arenas that keep their blocks from one frame to the next, allocations in the caller's buffer, freed all at once or back to a marker, object pools at stable addresses, `std::pmr` resources for the standard containers, with freed memory caught by AddressSanitizer; size literals (`4_MiB`); header-only |
| 🔣 [Encoding](modules/Encoding/README.md) | `NVLib::Encoding` | Core | Bytes as hexadecimal text and back, hex dumps, Base32 for codes typed by people, Base64 in the standard and URL-safe alphabets, percent-encoding and queries of URLs, strict decoding, the `_hex` literal for bytes known at compile time; header-only |
| 🆔 [Uuid](modules/Uuid/README.md) | `NVLib::Uuid` | Core | Unique identifiers of 16 bytes (RFC 9562), random (version 4) or ordered by time (version 7), strict parsing and canonical text, ordering and hashing for the keys of a table, `std::format` support, the `_uuid` literal |
| 🌐 [Unicode](modules/Unicode/README.md) | `NVLib::Unicode` | Core | Text in UTF-8, one code point at a time: read strictly, written at the end of a string or as a new one, without locale, at compile time or at run time; header-only |
| 📦 All | `NVLib::NVLib` | every module | Links every module; `<NVLib/NVLib.hpp>` includes them all |

A module brings its dependencies with it: linking `NVLib::String` also links `NVLib::Hash` and `NVLib::Core`. Include one header (`<NVLib/String/Split.hpp>`), a module's header (`<NVLib/String/String.hpp>`), or `<NVLib/NVLib.hpp>` for everything.

## 🛠 Getting Started

**Requirements:** a C++23 compiler (GCC 14+; Clang and MSVC are not tested yet) and CMake 3.28+.

Add NVLib to your `CMakeLists.txt` with FetchContent, and link the modules you use: only those are built.

```cmake
include(FetchContent)
FetchContent_Declare(NVLib
    GIT_REPOSITORY https://github.com/NetcatRunner/NVLib.git
    GIT_TAG v0.5.0
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(NVLib)

target_link_libraries(my_app PRIVATE NVLib::String NVLib::Maths)   # or NVLib::NVLib, for every module
```

Or install it, and ask `find_package` for the modules you use:

```bash
cmake --workflow --preset release
cmake --install build/release --prefix /path/to/install
```

```cmake
find_package(NVLib 0.5 CONFIG REQUIRED COMPONENTS String Maths)   # with -DCMAKE_PREFIX_PATH=/path/to/install
target_link_libraries(my_app PRIVATE NVLib::String NVLib::Maths)
```

Without `COMPONENTS`, `find_package(NVLib)` loads every installed module and `NVLib::NVLib`. A component that is not installed makes a `REQUIRED` call fail, naming it.

| CMake option | Default | Description |
|---|---|---|
| `BUILD_SHARED_LIBS` | `OFF` | Build the modules as shared libraries |
| `NVLIB_BUILD_TESTS` | `ON` for the main project | Build the unit tests (requires GoogleTest, through vcpkg) |
| `NVLIB_BUILD_EXAMPLES` | `ON` for the main project | Build the examples |
| `NVLIB_INSTALL` | `ON` for the main project | Generate the install rules and the CMake package |
| `NVLIB_WERROR` | `OFF` (`ON` in the presets) | Treat warnings as errors |

## 💻 Usage Example

Here is a quick glimpse of how easy it is to use NVLib in your main application:

```cpp
#include <NVLib/NVLib.hpp>

#include <print>
#include <string>
#include <vector>

int main() {
    std::println("{}", NVLib::buildDescription());   // NVLib 0.5.0 (GCC, Release)

    const std::vector<std::string> words = {"alpha", "beta", "gamma"};
    std::println("{}", NVLib::String::join(words, ", "));        // alpha, beta, gamma
    std::println("{}", NVLib::String::join({1, 2, 3}, " + "));   // 1 + 2 + 3
}
```

Every module has its examples, in `modules/<Module>/examples/`.

## 🤝 Community & Contributing

**NVLib is a community-driven library.** Whether you want to fix a bug, add a function, add a module or fix a typo, your help is welcome: see [CONTRIBUTING.md](CONTRIBUTING.md) to get started, and [CHANGELOG.md](CHANGELOG.md) for what changed in each release. To report a security problem, follow [SECURITY.md](SECURITY.md).

## 📄 License

Distributed under the MIT License. See [LICENSE](LICENSE) for more information.
