/// @file
/// @brief Bit manipulation on unsigned integers: single bits, bit ranges, and iteration over the set bits.
#pragma once

#include <bit>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <limits>
#include <ranges>

namespace NVLib::Utility {

    /// An unsigned integer type other than `bool`. Signed types are refused: shifting them is error-prone.
    template <typename T>
    concept UnsignedInteger = std::unsigned_integral<T> && !std::same_as<T, bool>;

    /// `count` bits of an integer, starting at bit `offset` (bit 0 is the lowest).
    struct BitRange final {
        unsigned offset = 0;
        unsigned count = 0;
    };

    namespace detail {

        template <UnsignedInteger T>
        inline constexpr unsigned kBitCount = std::numeric_limits<T>::digits;

        /// The mask with only bit `index` set.
        template <UnsignedInteger T>
        [[nodiscard]] constexpr T bitAt(unsigned index) noexcept
        {
            assert(index < kBitCount<T> && "the index is beyond the last bit of the integer");
            return static_cast<T>(T{1} << index);
        }

        /// Whether `range` fits in a `T`, checked without computing `offset + count`, which could overflow.
        template <UnsignedInteger T>
        [[nodiscard]] constexpr bool holds(BitRange range) noexcept
        {
            return range.offset <= kBitCount<T> && range.count <= kBitCount<T> - range.offset;
        }

        /// Iterates over the indexes of the set bits. Its state is the bits left, so the end iterator holds 0.
        template <UnsignedInteger T>
        class SetBitIterator final {
        public:
            using iterator_concept = std::forward_iterator_tag;
            using value_type = unsigned;
            using difference_type = std::ptrdiff_t;

            constexpr SetBitIterator() noexcept = default;
            constexpr explicit SetBitIterator(T bits) noexcept : _bits(bits) {}

            [[nodiscard]] constexpr unsigned operator*() const noexcept { return static_cast<unsigned>(std::countr_zero(_bits)); }

            constexpr SetBitIterator& operator++() noexcept
            {
                _bits = static_cast<T>(_bits & (_bits - 1));   // clears the lowest set bit
                return *this;
            }

            constexpr SetBitIterator operator++(int) noexcept
            {
                const SetBitIterator previous = *this;
                ++*this;
                return previous;
            }

            [[nodiscard]] friend constexpr bool operator==(SetBitIterator left, SetBitIterator right) noexcept = default;

        private:
            T _bits = 0;
        };
    }

    /// @name One bit
    /// Bit `index`, 0 being the lowest. The functions return the new value and leave the argument unchanged:
    /// `mask = setBit(mask, 3)`. An index past the last bit is an `assert`. For counting, rotating, powers of two and byte
    /// order, use `<bit>`: `std::popcount()`, `std::rotl()`, `std::bit_ceil()`, `std::byteswap()`.
    /// @{

    /// Whether bit `index` of `value` is set.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr bool hasBit(T value, unsigned index) noexcept
    {
        return (value & detail::bitAt<T>(index)) != 0;
    }

    /// `value` with bit `index` set.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T setBit(T value, unsigned index) noexcept
    {
        return static_cast<T>(value | detail::bitAt<T>(index));
    }

    /// `value` with bit `index` cleared.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T clearBit(T value, unsigned index) noexcept
    {
        return static_cast<T>(value & ~detail::bitAt<T>(index));
    }

    /// `value` with bit `index` flipped.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T toggleBit(T value, unsigned index) noexcept
    {
        return static_cast<T>(value ^ detail::bitAt<T>(index));
    }

    /// @}

    /// @name Bit ranges
    /// For the fields of a network header, a hardware register or a packed format. A range past the end of the integer is an
    /// `assert`; an empty range (`count` 0) is valid.
    /// @{

    /// The mask of the `count` lowest bits, `count` from 0 to the width of `T`: `lowBits<std::uint8_t>(3)` is `0b111`.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T lowBits(unsigned count) noexcept
    {
        assert(count <= detail::kBitCount<T> && "lowBits(): more bits than the integer has");
        if (count == 0)
            return 0;   // a shift by the full width is undefined
        return static_cast<T>(std::numeric_limits<T>::max() >> (detail::kBitCount<T> - count));
    }

    /// The bits of `value` in `range`, shifted down: `extractBits(header, {.offset = 28, .count = 4})` is the IPv4 version.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T extractBits(T value, BitRange range) noexcept
    {
        assert(detail::holds<T>(range) && "extractBits(): the range goes past the end of the integer");
        if (range.count == 0)
            return 0;
        return static_cast<T>((value >> range.offset) & lowBits<T>(range.count));
    }

    /// `value` with `field` written into `range`, the other bits unchanged. A `field` that does not fit is an `assert`.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T insertBits(T value, BitRange range, T field) noexcept
    {
        assert(detail::holds<T>(range) && "insertBits(): the range goes past the end of the integer");
        assert(field <= lowBits<T>(range.count) && "insertBits(): the field does not fit in the range");
        if (range.count == 0)
            return value;
        const T mask = static_cast<T>(lowBits<T>(range.count) << range.offset);
        return static_cast<T>((value & ~mask) | (field << range.offset));
    }

    /// @}

    /// The indexes of the set bits, lowest first: `setBits(0b1010u)` gives 1, 3. One step per set bit, not per bit of `T`:
    /// ```cpp
    /// for (const unsigned component : setBits(entity.mask))
    ///     storages[component].remove(entity);
    /// ```
    /// The range holds a copy of `value`, and composes with views: `setBits(mask) | std::views::transform(nameOf)`.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr std::ranges::subrange<detail::SetBitIterator<T>> setBits(T value) noexcept
    {
        return {detail::SetBitIterator<T>(value), detail::SetBitIterator<T>()};
    }
}
