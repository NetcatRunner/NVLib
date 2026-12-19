/// @file
/// @brief Utility::BitField: named bit fields packed in one integer, with the same layout on every compiler.
#pragma once

#include <NVLib/Utility/Bits.hpp>

#include <cassert>
#include <concepts>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace NVLib::Utility {

    /// What a field can hold: an unsigned integer, a `bool`, or an enum with an unsigned underlying type.
    template <typename V>
    concept FieldValue = UnsignedInteger<V> || std::same_as<V, bool> || (std::is_enum_v<V> && UnsignedInteger<std::underlying_type_t<V>>);

    namespace detail {

        /// `value` as an integer: its underlying value for an enum, `value` itself otherwise.
        template <FieldValue V>
        [[nodiscard]] constexpr auto fieldBits(V value) noexcept
        {
            if constexpr (std::is_enum_v<V>)
                return std::to_underlying(value);
            else
                return value;
        }

        /// The bit width of a `V`: 1 for `bool`, 8 for an enum on `std::uint8_t`.
        template <FieldValue V>
        inline constexpr unsigned kValueBitCount = std::numeric_limits<decltype(fieldBits(V{}))>::digits;
    }

    /// `Width` bits of a `Storage` starting at bit `Offset`, read and written as a `Value`. A field is a type, not an object:
    /// unlike C++ bit-fields, its layout is fixed by the code, so the integer can be stored, sent and compared.
    /// ```cpp
    /// using Depth    = BitField<std::uint64_t, 0, 24>;
    /// using Material = BitField<std::uint64_t, Depth::kEnd, 24>;
    /// using Layer    = BitField<std::uint64_t, Material::kEnd, 8, RenderLayer>;
    /// static_assert((Depth::kMask & Material::kMask) == 0);   // two fields that overlap do not compile
    ///
    /// key = Layer::with(key, RenderLayer::Opaque);
    /// ```
    /// A field past the end of `Storage`, or wider than `Value`, does not compile. The byte order of the integer, in a file or on
    /// the network, is up to the code that writes it.
    template <UnsignedInteger Storage, unsigned Offset, unsigned Width, FieldValue Value = Storage>
        requires(Width > 0 && detail::holds<Storage>({.offset = Offset, .count = Width}) && Width <= detail::kValueBitCount<Value>)
    struct BitField final {
        static constexpr unsigned kOffset = Offset;                              ///< The first bit of the field.
        static constexpr unsigned kWidth = Width;                                ///< The number of bits of the field.
        static constexpr unsigned kEnd = Offset + Width;                         ///< The bit past the field: the offset of the next one.
        static constexpr Storage kMax = lowBits<Storage>(Width);                 ///< The largest value that fits.
        static constexpr Storage kMask = static_cast<Storage>(kMax << Offset);   ///< The mask of the field in `Storage`.

        /// The field read from `storage`. For an enum, any bit pattern is returned, named or not: validate it when the integer
        /// comes from a file or the network.
        [[nodiscard]] static constexpr Value get(Storage storage) noexcept
        {
            return static_cast<Value>(extractBits(storage, {.offset = Offset, .count = Width}));
        }

        /// `storage` with `value` written into the field, the other bits unchanged. A value that does not fit is an `assert`;
        /// without asserts, only its low `Width` bits are written, so the other fields never change.
        [[nodiscard]] static constexpr Storage with(Storage storage, Value value) noexcept
        {
            assert(fits(value) && "BitField::with(): the value does not fit in the field");
            const auto bits = static_cast<Storage>(detail::fieldBits(value) & kMax);
            return insertBits(storage, {.offset = Offset, .count = Width}, bits);
        }

        /// Whether `value` fits in the field: check external values with it before with().
        [[nodiscard]] static constexpr bool fits(Value value) noexcept { return static_cast<std::uint64_t>(detail::fieldBits(value)) <= kMax; }
    };
}
