/// @file
/// @brief Base32 with NVLib::Encoding: a two-factor secret, a code typed by a person, and the strict decoding of what comes back.

#include <NVLib/Encoding/Base32.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <print>
#include <string>

namespace Encoding = NVLib::Encoding;

int main()
{
    // The secret of a two-factor app, in the link of its QR code (the secret of RFC 6238).
    const std::string secret = Encoding::toBase32("12345678901234567890");
    std::println("otpauth://totp/NVLib?secret={}", secret);   // otpauth://totp/NVLib?secret=GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ

    // An invitation code, read aloud and typed by a person.
    constexpr std::array kInvitation = {std::byte{0x3B}, std::byte{0x9A}, std::byte{0xCA}, std::byte{0x07}, std::byte{0x5E}};
    const std::string code = Encoding::toBase32(kInvitation, Encoding::Base32Alphabet::Crockford);
    std::println("Your code: {}-{}", code.substr(0, 4), code.substr(4));   // Your code: 7EDC-M1TY

    // Typed in lower case, with 'l' for '1' and the hyphen: the same bytes.
    const auto typed = Encoding::fromBase32("7edc-mlty", Encoding::Base32Alphabet::Crockford);
    std::println("{}", typed.has_value() && std::ranges::equal(*typed, kInvitation));   // true

    // Input from outside is decoded strictly.
    std::println("{}", Encoding::fromBase32("MY=====").has_value());     // false
    std::println("{}", Encoding::fromBase32("MZ======").has_value());    // false
    std::println("{}", Encoding::fromBase32("my").has_value());          // true

    return EXIT_SUCCESS;
}
