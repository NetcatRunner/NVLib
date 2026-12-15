# 🖥️ NVLib::System

What a program needs to know about the system it runs on: the platform it is built for, and its environment variables.

| | |
|---|---|
| **Target** | `NVLib::System`, compiled (`libNVLibSystem`) |
| **Depends on** | `NVLib::Core`, `NVLib::String` |
| **Namespace** | `NVLib::System` |
| **Everything** | `#include <NVLib/System/System.hpp>` |
| **Platforms** | `Platform.hpp` everywhere; `Environment.hpp` on Linux, elsewhere no variable is found and none can be set |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/System/Platform.hpp>` | `kOperatingSystem`, `kArchitecture` and `kIsPosix`, constants for `if constexpr` |
| `<NVLib/System/Environment.hpp>` | `getEnv()`, `getEnvAs()`, `setEnv()`, `unsetEnv()`, `environment()` |

## Example

```cpp
#include <NVLib/System/Environment.hpp>
#include <NVLib/System/Platform.hpp>

#include <print>

namespace System = NVLib::System;

int main()
{
    std::println("{} on {}", System::toString(System::kOperatingSystem),
                 System::toString(System::kArchitecture));              // e.g. Linux on x86-64

    // A setting with a default, when the variable is not set or not a number.
    std::println("port: {}", System::getEnvAs<int>("PORT").value_or(8080));   // e.g. port: 8080
}
```

> [!WARNING]
> The environment belongs to the whole process and is not thread-safe: change it at startup, before starting threads.

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
