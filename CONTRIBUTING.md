# Contributing

Thanks for helping to improve NVLib! Bug reports, ideas and pull requests are all welcome.

## Report a bug or suggest a feature

Open an [issue](https://github.com/NetcatRunner/NVLib/issues) from one of the templates: it asks for the steps to reproduce the problem, your compiler and your operating system. A security problem goes through [SECURITY.md](SECURITY.md) instead.

## Build and test

You need a C++23 compiler (GCC 14+), CMake 3.28+, Ninja and [vcpkg](https://vcpkg.io), with `VCPKG_ROOT` set. vcpkg installs GoogleTest for the tests.

```bash
cmake --workflow --preset debug   # configure, build and test
```

| Preset | What for |
|---|---|
| `debug` | Daily work: develop, step through, test |
| `release` | What ships: optimized, link-time optimization |
| `shared` | The shared libraries: a public function without its `NVLIB_<MODULE>_API` fails the link |
| `asan` | AddressSanitizer and UndefinedBehaviorSanitizer |
| `tsan` | ThreadSanitizer (Linux and macOS) |

The CI runs `debug`, `release`, `shared` and `asan` on every pull request, and on `main` after each merge; it also builds a client project with `find_package` and with FetchContent. In VS Code, pick a preset with **CMake: Select Configure Preset**.

To work on one module, build its tests, which builds only the module and its dependencies, and run them by their label:

```bash
cmake --build --preset debug --target NVLibStringTests && ctest --preset debug -L String
```

Tests use [GoogleTest](https://google.github.io/googletest/), one `<Name>Tests.cpp` file per header in the `tests/` folder of its module, listed in the `CMakeLists.txt` of that folder; the suite is `<Module><Name>Tests`:

```cpp
#include <NVLib/String/Join.hpp>

#include <gtest/gtest.h>

TEST(StringJoinTests, JoinsWithSeparator)
{
    EXPECT_EQ(NVLib::String::join({"a", "b"}, "-"), "a-b");
}
```

## Project layout

| Path | Contents |
|---|---|
| `modules/<Module>/include/NVLib/<Module>/` | The public headers of a module, with its header `<Module>.hpp` that includes them all |
| `modules/<Module>/src/` | Its implementation: a module without sources is header-only |
| `modules/<Module>/tests/` | Its unit tests: the executable `NVLib<Module>Tests`, label `<Module>` |
| `modules/<Module>/examples/` | Its examples: one executable `NVLib<Module><Name>Example` per file |
| `modules/<Module>/CMakeLists.txt` | Plain CMake: the library `NVLib_<Module>` (alias `NVLib::<Module>`), its headers and the modules it links |
| `modules/<Module>/{src,tests,examples}/CMakeLists.txt` | The files of each folder, listed: its sources, its test executable, its examples |
| `modules/CMakeLists.txt` | The modules in dependency order, and `NVLib::NVLib` with its header `modules/include/NVLib/NVLib.hpp` |
| `cmake/` | CMake modules: options, flags, `nvlib_set_module_defaults()`, install and package |
| `tests/FindPackage/`, `tests/FetchContent/` | Two client projects, built by the CI: one finds the installed package, one fetches NVLib with FetchContent |

A module links the modules it uses with `target_link_libraries()`, `NVLib::Core` always: it sees only their headers, so including the header of a module it does not link does not compile. It may use only the modules added before it in `modules/CMakeLists.txt`, so no dependency cycle is possible.

A new module `Foo` gets the folder `modules/Foo/` with its `CMakeLists.txt` files (copy a module of the same kind: `Hash` is header-only, `String` is compiled) and its `README.md`, its `add_subdirectory()` in `modules/CMakeLists.txt` after the modules it uses, its target in `NVLib::NVLib` (same file), its target and its headers in `cmake/NVLibInstall.cmake`, its header in `modules/include/NVLib/NVLib.hpp`, and its line in the module table of the README.

## Code style

- C++23 without warnings: the presets build with `-Wall -Wextra -Wpedantic -Wconversion -Werror`, and the code passes [`.clang-tidy`](.clang-tidy).
- Format with [`.clang-format`](.clang-format) before committing: `clang-format -i <files>`.
- Folders, files and types in `PascalCase`, functions and variables in `camelCase`, constants start with `k` (`kMaxSize`), private members start with `_`, macros are `NVLIB_UPPER_CASE`.
- Include public headers with angle brackets: `#include <NVLib/String/Join.hpp>`.
- Mark every non-inline public function with its module's macro, `NVLIB_<MODULE>_API` from `<NVLib/<Module>/Export.hpp>`, and its result with `[[nodiscard]]` when ignoring it is a bug.
- Report expected failures with `std::optional`, `std::expected` or `bool` instead of exceptions, and use `assert` for programming errors.
- Prefer simple, readable code over clever optimizations.
- Document public functions and classes with a short `///` comment, like the existing headers.

## Pull requests

1. Open or pick an issue, then create a branch from `main`: `git switch -c feat/string/split` (`<type>/<module>/<subject>`, see [docs/WORKFLOW.md](docs/WORKFLOW.md)).
2. Write focused commits that follow [Conventional Commits](https://www.conventionalcommits.org): `feat(string): add split()`, `fix(string): ...`, `build: ...`, `ci: ...`, `docs: ...`, `test: ...`, `refactor: ...`.
3. Check that the build and the tests pass, and note your change at the top of [CHANGELOG.md](CHANGELOG.md), under the `Unreleased` heading.
4. Open a pull request that explains what changes and why, and links its issue (`Closes #12`). Pull requests are squash-merged: their title becomes the commit on `main`.

Releases follow [Semantic Versioning](https://semver.org/): a breaking change bumps the major version, and before `1.0.0` the minor version.
