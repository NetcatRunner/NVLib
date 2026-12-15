# ⚙️ NVLib::Core

The base of every module: the version of NVLib, the one your code was compiled against and the one it runs with.

| | |
|---|---|
| **Target** | `NVLib::Core`, compiled (`libNVLibCore`) |
| **Depends on** | nothing |
| **Namespace** | `NVLib` |
| **Everything** | `#include <NVLib/Core/Core.hpp>` |

Every other module links Core: you rarely link it yourself.

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/Core/Version.hpp>` | `versionMajor()`, `versionMinor()`, `versionPatch()` from the headers; `versionString()` and `buildDescription()` from the binary |

## Example

```cpp
#include <NVLib/Core/Version.hpp>

#include <print>

int main()
{
    static_assert(NVLib::versionMajor() == 0);          // the headers, at compile time
    std::println("{}", NVLib::versionString());         // e.g. 0.5.0
    std::println("{}", NVLib::buildDescription());      // e.g. NVLib 0.5.0 (GCC, Release)
}
```

With shared libraries, the two can differ: the headers give the version you compiled with, the binary the one installed.

[All the modules](../../README.md#-modules)
