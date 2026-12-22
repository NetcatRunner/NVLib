# 🌐 NVLib::Unicode

Text in UTF-8, by code point: the escape of a JSON string, the glyph of a letter, a key typed by a person. Reading is strict: an overlong form, a surrogate or a cut sequence is refused, never guessed, and nothing is read past the end of the text. Everything is `constexpr`, without locale.

| | |
|---|---|
| **Target** | `NVLib::Unicode`, header-only |
| **Depends on** | `NVLib::Core` |
| **Namespace** | `NVLib::Unicode` |
| **Everything** | `#include <NVLib/Unicode/Unicode.hpp>` |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/Unicode/CodePoint.hpp>` | `decodeUtf8()`, the first code point of a text and its number of bytes (`DecodedCodePoint`); `appendUtf8()` and `toUtf8()`, a code point at the end of a string or as a new one, without allocating for so few bytes. `utf8Size()`, `isScalarValue()` and `kReplacementCharacter`, the `�` of an invalid sequence. For parsers, fonts and text input |

## Example

```cpp
#include <NVLib/Unicode/Unicode.hpp>

#include <cstdint>
#include <print>
#include <string>
#include <string_view>

namespace Unicode = NVLib::Unicode;

int main()
{
    // The escape \u00e9 of a JSON string, in UTF-8.
    std::string city = "Orl";
    if (Unicode::appendUtf8(city, 0x00E9))
        city += "ans";
    std::println("{}, {} bytes", city, city.size());   // Orléans, 8 bytes

    // The code points of a text, to draw the glyph of each.
    std::string_view rest = "é€";
    while (const auto decoded = Unicode::decodeUtf8(rest)) {
        std::println("U+{:04X}, size {}", static_cast<std::uint32_t>(decoded->value), decoded->size);
        rest.remove_prefix(decoded->size);
    }
    // U+00E9, size 2
    // U+20AC, size 3

    // Strict reading: '/' written in two bytes, a classic way around a path filter.
    std::println("{}", Unicode::decodeUtf8("\xC0\xAF").has_value());   // false
}
```

> [!WARNING]
> A code point is not always a visible character: `é` can be `e` followed by an accent, and a flag is two code points. Never take their number for a width on the screen.

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
