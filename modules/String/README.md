# 🔤 NVLib::String

Everyday string work without exceptions and without the locale: split, join, trim, replace, compare, parse.

| | |
|---|---|
| **Target** | `NVLib::String`, compiled (`libNVLibString`) |
| **Depends on** | `NVLib::Core`, `NVLib::Hash` |
| **Namespace** | `NVLib::String` |
| **Everything** | `#include <NVLib/String/String.hpp>` |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/String/Case.hpp>` | Converting the case of a string |
| `<NVLib/String/Char.hpp>` | Classifying and converting characters, at compile time |
| `<NVLib/String/Compare.hpp>` | Searching and comparing, with or without the case |
| `<NVLib/String/Join.hpp>` | Joining strings and numbers with a separator |
| `<NVLib/String/Parse.hpp>` | Parsing numbers and booleans into a `std::optional` |
| `<NVLib/String/Replace.hpp>` | Replacing the occurrences of a substring |
| `<NVLib/String/Split.hpp>` | Splitting on delimiters, into views, strings, or with quotes |
| `<NVLib/String/Trim.hpp>` | Trimming whitespace, or any characters |

Only ASCII letters change case or compare without it; every other byte, UTF-8 included, is kept as it is.

## Example

```cpp
#include <NVLib/String/Join.hpp>
#include <NVLib/String/Parse.hpp>
#include <NVLib/String/Split.hpp>
#include <NVLib/String/Trim.hpp>

#include <cstdint>
#include <print>
#include <string>

namespace Str = NVLib::String;

int main()
{
    const std::string csv = "alpha, beta,,gamma";
    std::println("{}", Str::join(Str::split(csv, ", "), " | "));               // alpha | beta | gamma

    std::println("[{}]", Str::trimView("  hello  "));                          // [hello]
    std::println("{}", Str::parseNumber<std::uint16_t>("8080").value_or(0));   // 8080
    std::println("{}", Str::parseNumber<int>("many").has_value());             // false
}
```

> [!IMPORTANT]
> `split()` and the `…View()` functions return views into their argument: keep it alive, or use `splitString()` and the `…Copy()` functions.

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
