/// @file
/// @brief Base64 with NVLib::Encoding: HTTP headers, JSON, URLs, and the strict decoding of what comes back.

#include <NVLib/Encoding/Base64.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <print>
#include <string>

namespace Encoding = NVLib::Encoding;

int main()
{
    // The header of HTTP Basic authentication (RFC 7617).
    std::println("Authorization: Basic {}", Encoding::toBase64("Aladdin:open sesame"));   // Authorization: Basic QWxhZGRpbjpvcGVuIHNlc2FtZQ==

    // Bytes in a JSON document, and back.
    constexpr std::array kThumbnail = {std::byte{0x89}, std::byte{0x50}, std::byte{0x4E}, std::byte{0x47}};
    const std::string field = Encoding::toBase64(kThumbnail);
    std::println(R"({{"thumbnail": "{}"}})", field);   // {"thumbnail": "iVBORw=="}
    const auto thumbnail = Encoding::fromBase64(field);
    std::println("{}", thumbnail.has_value() && std::ranges::equal(*thumbnail, kThumbnail));   // true

    // A token in a URL: '-' and '_' instead of '+' and '/', and no padding.
    constexpr std::array kToken = {std::byte{0xFB}, std::byte{0xB3}, std::byte{0xEF}, std::byte{0xD2}, std::byte{0x7F},
                                   std::byte{0xF1}, std::byte{0x5A}, std::byte{0x08}, std::byte{0xC4}};
    std::println("/reset?token={}", Encoding::toBase64(kToken, Encoding::Base64Alphabet::Url));   // /reset?token=-7Pv0n_xWgjE
    std::println("{}", Encoding::toBase64(kToken));                                                // +7Pv0n/xWgjE

    // Input from outside is decoded strictly.
    std::println("{}", Encoding::fromBase64("Zm9v\n").has_value());   // false
    std::println("{}", Encoding::fromBase64("Zh==").has_value());     // false
    std::println("{}", Encoding::fromBase64("Zg==").has_value());     // true

    return EXIT_SUCCESS;
}
