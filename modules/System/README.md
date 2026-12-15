# 🖥️ NVLib::System

What a program needs to know about the system it runs on: its platform, its environment variables, the paths to its files,
the processor, the memory, the host and the terminal.

| | |
|---|---|
| **Target** | `NVLib::System`, compiled (`libNVLibSystem`) |
| **Depends on** | `NVLib::Core`, `NVLib::String` |
| **Namespace** | `NVLib::System` |
| **Everything** | `#include <NVLib/System/System.hpp>` |
| **Platforms** | `Platform.hpp` everywhere, the others on Linux; elsewhere, they compile and answer that the value is unknown |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/System/Platform.hpp>` | `kOperatingSystem`, `kArchitecture` and `kIsPosix`, constants for `if constexpr` |
| `<NVLib/System/Environment.hpp>` | Environment variables read as text, a number or a `bool`, set, removed and listed |
| `<NVLib/System/Paths.hpp>` | The running executable and its folder; the home, settings, cache, data and state folders of the user |
| `<NVLib/System/Cpu.hpp>` | The CPUs of the machine and those the process may use, the physical cores, the name of the processor |
| `<NVLib/System/Memory.hpp>` | The memory of the machine, what is still available, what the process uses, the size of a page |
| `<NVLib/System/Host.hpp>` | The name and version of the system, the kernel, the processor, the machine and the user; the uptime |
| `<NVLib/System/Terminal.hpp>` | Whether a standard stream is a terminal, its size, and whether to write colors to it (`NO_COLOR`, `FORCE_COLOR`) |

## Example

```cpp
#include <NVLib/System/System.hpp>

#include <print>

namespace System = NVLib::System;

int main()
{
    std::println("{} on {}", System::osName().value_or("an unknown system"),
                 System::toString(System::machineArchitecture()));            // e.g. Ubuntu 24.04.1 LTS on x86-64

    // A setting with a default, when the variable is not set or not a number.
    std::println("port: {}", System::getEnvAs<int>("PORT").value_or(8080));   // e.g. port: 8080

    // What is shipped next to the program, and the settings of its user.
    if (const auto folder = System::executableDirectory())
        std::println("{}", (*folder / "assets").string());                    // e.g. /opt/app/bin/assets
    if (const auto config = System::configDirectory())
        std::println("{}", (*config / "app").string());                       // e.g. /home/user/.config/app

    // The size of a thread pool, and the memory still available.
    std::println("{} threads", System::availableCpuCount());                  // e.g. 8 threads
    if (const auto memory = System::availableMemory())
        std::println("{} MiB available", *memory / (1024 * 1024));            // e.g. 6361 MiB available
}
```

> [!WARNING]
> The environment belongs to the whole process and is not thread-safe: change it at startup, before starting threads.

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
