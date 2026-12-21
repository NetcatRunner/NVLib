/// @file
/// @brief Encoding::encodeUrl() and Encoding::decodeUrl(): text in a URL, and back; the query of a URL.
#pragma once

#include <NVLib/Encoding/Hex.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace NVLib::Encoding {

    /// How a space is written in a URL.
    enum class UrlEncoding : std::uint8_t {
        Component,   ///< RFC 3986: a space is `%20`. Path segments, any part of a URL.
        Form,        ///< HTML forms: a space is `+`, both ways. Queries.
    };

    // NOLINTBEGIN(readability-redundant-member-init): without `{}`, GCC warns on `{.name = "debug"}`

    /// A parameter of a query, decoded: `{"q", "rock & roll"}` for `q=rock+%26+roll`.
    struct QueryParameter {
        std::string name{};    ///< Before the first `=`.
        std::string value{};   ///< After it; empty without `=`.

        [[nodiscard]] constexpr bool operator==(const QueryParameter&) const = default;
    };

    // NOLINTEND(readability-redundant-member-init)

    namespace detail {

        inline constexpr std::string_view kUrlUnreserved = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~";
        inline constexpr std::string_view kUrlHexDigits = "0123456789ABCDEF";
        inline constexpr std::size_t kUrlEscapeSize = 3;   // "%XX"

        /// Whether each character is unreserved (RFC 3986); built at compile time.
        inline constexpr std::array<bool, 256> kIsUrlUnreserved = [] {
            std::array<bool, 256> unreserved{};
            for (const char character : kUrlUnreserved)
                unreserved[static_cast<unsigned char>(character)] = true;
            return unreserved;
        }();

        /// Whether `character` is written as `%XX`.
        [[nodiscard]] constexpr bool needsEscape(char character, UrlEncoding encoding) noexcept
        {
            return !kIsUrlUnreserved[static_cast<unsigned char>(character)] && (character != ' ' || encoding != UrlEncoding::Form);
        }

        /// The length of encodeUrl() of `text`.
        [[nodiscard]] constexpr std::size_t encodedUrlSize(std::string_view text, UrlEncoding encoding) noexcept
        {
            std::size_t size = 0;
            for (const char character : text)
                size += needsEscape(character, encoding) ? kUrlEscapeSize : 1;
            return size;
        }

        /// Writes encodeUrl() of `text` at `out`; returns the end of what it wrote.
        constexpr std::string::iterator writeEncodedUrl(std::string_view text, UrlEncoding encoding, std::string::iterator out) noexcept
        {
            for (const char character : text) {
                if (needsEscape(character, encoding)) {
                    const auto byte = static_cast<unsigned char>(character);
                    *out++ = '%';
                    *out++ = kUrlHexDigits[byte / kUrlHexDigits.size()];
                    *out++ = kUrlHexDigits[byte % kUrlHexDigits.size()];
                } else {
                    *out++ = character == ' ' ? '+' : character;
                }
            }
            return out;
        }
    }

    /// @name URL encoding
    /// [RFC 3986](https://www.rfc-editor.org/rfc/rfc3986): letters, digits and `-._~` stay, every other byte is `%XX`:
    /// `é` is `%C3%A9`. For one part of a URL (a name, a value, a path segment), never a whole one: `/`, `?` and `&` are
    /// encoded too. Empty in, empty out; one allocation.
    /// @{

    /// `text` encoded for a URL: `encodeUrl("rock & roll")` gives `"rock%20%26%20roll"`, or `"rock+%26+roll"` with Form.
    [[nodiscard]] constexpr std::string encodeUrl(std::string_view text, UrlEncoding encoding = UrlEncoding::Component)
    {
        std::string encoded(detail::encodedUrlSize(text, encoding), '\0');
        detail::writeEncodedUrl(text, encoding, encoded.begin());
        return encoded;
    }

    /// The decoded `text`: `%XX` in either case, any other character unchanged. std::nullopt for a `%` without two digits.
    /// @warning The result can hold anything (`%00`, `..%2F`, invalid UTF-8): decode once, then check it before using it.
    [[nodiscard]] constexpr std::optional<std::string> decodeUrl(std::string_view text, UrlEncoding encoding = UrlEncoding::Component)
    {
        std::string decoded(text.size(), '\0');   // the longest it can be
        auto out = decoded.begin();
        for (std::size_t index = 0; index < text.size(); ++index) {
            if (text[index] == '%') {
                const auto byte = fromHexArray<1>(text.substr(index + 1, 2));
                if (!byte)
                    return std::nullopt;
                *out++ = static_cast<char>(byte->front());
                index += detail::kUrlEscapeSize - 1;
            } else {
                *out++ = text[index] == '+' && encoding == UrlEncoding::Form ? ' ' : text[index];
            }
        }
        decoded.erase(out, decoded.end());
        return decoded;
    }

    /// @}

    /// @name Query
    /// The part of a URL after `?`: `name=value` pairs joined by `&`, encoded with Form. The order and the repeated names
    /// are kept.
    /// @{

    /// The query of `parameters`, without `?`: `q=rock+%26+roll&page=2`. An empty value gives `name=`.
    [[nodiscard]] constexpr std::string buildQuery(std::span<const QueryParameter> parameters)
    {
        std::size_t size = parameters.empty() ? 0 : parameters.size() - 1;   // the `&` between two parameters
        for (const QueryParameter& parameter : parameters)
            size += detail::encodedUrlSize(parameter.name, UrlEncoding::Form) + 1 + detail::encodedUrlSize(parameter.value, UrlEncoding::Form);

        std::string query(size, '\0');
        auto out = query.begin();
        for (std::size_t index = 0; index < parameters.size(); ++index) {
            if (index != 0)
                *out++ = '&';
            out = detail::writeEncodedUrl(parameters[index].name, UrlEncoding::Form, out);
            *out++ = '=';
            out = detail::writeEncodedUrl(parameters[index].value, UrlEncoding::Form, out);
        }
        return query;
    }

    /// The parameters of `query`, given without its `?`: split, then decoded. Empty parts are skipped: `a=1&&b` gives
    /// `{"a", "1"}` and `{"b", ""}`. std::nullopt if one part does not decode.
    /// @warning The result can hold anything, as with decodeUrl(): check it before using it.
    [[nodiscard]] constexpr std::optional<std::vector<QueryParameter>> parseQuery(std::string_view query)
    {
        std::vector<QueryParameter> parameters;
        parameters.reserve(query.empty() ? 0 : static_cast<std::size_t>(std::ranges::count(query, '&')) + 1);
        for (const auto part : std::views::split(query, '&')) {
            const std::string_view pair(part.begin(), part.end());
            if (pair.empty())
                continue;
            const std::size_t equals = pair.find('=');
            std::optional<std::string> name = decodeUrl(pair.substr(0, equals), UrlEncoding::Form);
            std::optional<std::string> value = decodeUrl(equals == std::string_view::npos ? std::string_view() : pair.substr(equals + 1), UrlEncoding::Form);
            if (!name || !value)
                return std::nullopt;
            parameters.push_back({.name = std::move(*name), .value = std::move(*value)});
        }
        return parameters;
    }

    /// @}
}
