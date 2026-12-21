/// @file
/// @brief `std::format` and `std::print` for Uuid::Uuid, with the format spec of a string. The only Uuid header that includes
/// `<format>`.
#pragma once
// IWYU pragma: always_keep — std::format finds this formatter by itself: an include that names nothing is still used

#include <NVLib/Uuid/Type.hpp>

#include <format>
#include <string_view>

/// An identifier as its canonical text, `f81d4fae-7dec-11d0-a765-00a0c91e6bf6`, without allocating, with the format spec of a
/// string: `{:>40}` aligns it, `{:.8}` keeps its first 8 characters. `char` only.
template <>
struct std::formatter<NVLib::Uuid::Uuid, char> {
    /// Reads the format spec of a string; an invalid one is a compile error with `std::format`, a `std::format_error` with
    /// `std::vformat`.
    constexpr auto parse(std::format_parse_context& context) { return _text.parse(context); }

    /// Writes `uuid`.
    template <typename Context>
    auto format(const NVLib::Uuid::Uuid& uuid, Context& context) const
    {
        const auto text = NVLib::Uuid::detail::toChars(uuid);
        return _text.format(std::string_view(text), context);
    }

private:
    std::formatter<std::string_view, char> _text;
};
