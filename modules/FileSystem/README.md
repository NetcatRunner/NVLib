# 🗂️ NVLib::FileSystem

What `std::filesystem` leaves out: whole files in one call, atomic writes, glob patterns, locks, memory-mapped and
temporary files. Every failure is a `std::expected<…, std::error_code>` that compares with `std::errc`, never an exception.

| | |
|---|---|
| **Target** | `NVLib::FileSystem`, compiled (`libNVLibFileSystem`) |
| **Depends on** | `NVLib::Core`, `NVLib::String` |
| **Namespace** | `NVLib::FileSystem` |
| **Everything** | `#include <NVLib/FileSystem/FileSystem.hpp>` |
| **Platforms** | Linux; elsewhere, what needs the system gives `std::errc::function_not_supported` |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/FileSystem/File.hpp>` | Whole files read, written, appended to, created, or replaced atomically |
| `<NVLib/FileSystem/Directory.hpp>` | Folders created private from the start, measured, and emptied |
| `<NVLib/FileSystem/Glob.hpp>` | `matchesGlob()` tests a path, `glob()` finds the entries of a folder |
| `<NVLib/FileSystem/MappedFile.hpp>` | A file read in place, mapped into memory without a copy |
| `<NVLib/FileSystem/FileLock.hpp>` | A lock shared by processes, released even after a crash |
| `<NVLib/FileSystem/Temporary.hpp>` | Unique, private temporary directories and files, removed at the end of their scope |

## Example

```cpp
#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/Glob.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

#include <cstdlib>
#include <print>

namespace Fs = NVLib::FileSystem;

int main()
{
    const auto folder = Fs::TemporaryDirectory::create();   // removed at the end
    if (!folder)
        return EXIT_FAILURE;

    // After a crash, the old settings or the new ones, never half of them.
    const auto settings = folder->path() / "settings.json";
    if (const auto saved = Fs::writeFileAtomic(settings, R"({"volume": 80})"); !saved)
        std::println("{}", saved.error().message());
    std::println("{}", Fs::readFile(settings).value_or("{}"));        // {"volume": 80}

    if (const auto found = Fs::glob(folder->path(), "**/*.json"))
        std::println("{} file", found->size());                       // 1 file
}
```

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
