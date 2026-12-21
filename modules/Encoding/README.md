# 🔣 NVLib::Encoding

Bytes as text, and back: a digest or a key in hexadecimal, a MAC address, binary data in JSON, an HTTP Basic header, a code typed by a person, a search in a URL, a packet to debug. Decoding is strict: what the specification does not allow is refused, never guessed. Everything is `constexpr`, without locale.

| | |
|---|---|
| **Target** | `NVLib::Encoding`, header-only |
| **Depends on** | `NVLib::Core` |
| **Namespace** | `NVLib::Encoding` |
| **Everything** | `#include <NVLib/Encoding/Encoding.hpp>` |

## Headers

| Header | What it gives |
|---|---|
| `<NVLib/Encoding/Base32.hpp>` | `toBase32()` and `fromBase32()`, the Base32 of RFC 4648 with padding, or the alphabet of Crockford without (`Base32Alphabet::Crockford`), which leaves out `I`, `L`, `O` and `U`. Both are read in either case; Crockford reads `I` and `L` as `1`, `O` as `0`, and skips hyphens. For two-factor secrets and codes typed by people |
| `<NVLib/Encoding/Base64.hpp>` | `toBase64()` and `fromBase64()`, the Base64 of RFC 4648: the standard alphabet with padding, or the URL-safe one without (`Base64Alphabet::Url`). Decoding refuses the other alphabet, whitespace, a wrong padding and non-zero trailing bits. For JSON, HTTP headers and tokens |
| `<NVLib/Encoding/Hex.hpp>` | `toHex()`, `fromHex()` and `fromHexArray<N>()`, bytes as hexadecimal text and back, with upper case and a separator on request (`00:1A:2B`). The `_hex` literal gives a `std::array<std::byte, N>` at compile time; a wrong one does not compile. For digests, keys, MAC addresses and file signatures |
| `<NVLib/Encoding/HexDump.hpp>` | `hexDump()`, bytes as offsets, hexadecimal and text side by side, in the layout of `hexdump -C`, with the bytes per line, the first offset and the number of bytes shown on request (`HexDumpOptions`). For packets, file formats and logs |
| `<NVLib/Encoding/Url.hpp>` | `encodeUrl()` and `decodeUrl()`, the percent-encoding of RFC 3986 for one part of a URL, or the one of HTML forms, where a space is `+` (`UrlEncoding::Form`). `buildQuery()` and `parseQuery()`, the query of a URL from its `QueryParameter`s, and back. For searches, links and HTTP servers |

## Example

```cpp
#include <NVLib/Encoding/Encoding.hpp>

#include <array>
#include <cstddef>
#include <print>
#include <vector>

using NVLib::Encoding::Literals::operator""_hex;

int main()
{
    // Bytes as hexadecimal text, and back.
    constexpr std::array kMac = {std::byte{0x00}, std::byte{0x1A}, std::byte{0x2B}, std::byte{0x3C}, std::byte{0x4D}, std::byte{0x5E}};
    std::println("{}", NVLib::Encoding::toHex(kMac, {.uppercase = true, .separator = ":"}));   // 00:1A:2B:3C:4D:5E
    std::println("{}", NVLib::Encoding::fromHex("DEADbeef").has_value());                      // true

    // Bytes known at compile time: the signature of every PNG file.
    constexpr auto kPngSignature = "89504e470d0a1a0a"_hex;
    std::println("{} bytes", kPngSignature.size());   // 8 bytes

    // Base64, for an HTTP header or a URL.
    std::println("Basic {}", NVLib::Encoding::toBase64("Aladdin:open sesame"));                           // Basic QWxhZGRpbjpvcGVuIHNlc2FtZQ==
    std::println("{}", NVLib::Encoding::toBase64(kPngSignature, NVLib::Encoding::Base64Alphabet::Url));   // iVBORw0KGgo

    // Base32, for a code read aloud and typed by a person.
    std::println("{}", NVLib::Encoding::toBase32(kPngSignature, NVLib::Encoding::Base32Alphabet::Crockford));   // H584WHRD18D0M

    // The query of a URL: the '&' of a value does not start another parameter.
    const std::vector<NVLib::Encoding::QueryParameter> search = {{"q", "rock & roll"}, {"page", "2"}};
    std::println("/search?{}", NVLib::Encoding::buildQuery(search));   // /search?q=rock+%26+roll&page=2

    // A packet to debug, as offsets, hexadecimal and text.
    std::print("{}", NVLib::Encoding::hexDump("GET / HTTP/1.1\r\n"));
    // 00000000  47 45 54 20 2f 20 48 54  54 50 2f 31 2e 31 0d 0a  |GET / HTTP/1.1..|

    // Strict decoding: a line break or non-zero trailing bits are refused.
    std::println("{}", NVLib::Encoding::fromBase64("Zm9v\n").has_value());   // false
    std::println("{}", NVLib::Encoding::fromBase64("Zh==").has_value());     // false
}
```

> [!WARNING]
> The hexadecimal, Base32 and Base64 functions are not constant-time: never use them on keys or passwords, the Crypto module imports those in constant time.
>
> `decodeUrl()` and `parseQuery()` can return anything (`%00`, `../`, invalid UTF-8): check the result before using it as a path.
>
> `hexDump()` shows every byte: never dump a key or a password in a log.

More in [`examples/`](examples) · [All the modules](../../README.md#-modules)
