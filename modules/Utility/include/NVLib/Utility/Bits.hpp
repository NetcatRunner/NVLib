/// @file
/// @brief The bits of an unsigned integer: one bit by its index, a field of several bits, and the indexes of the bits set.
#pragma once

#include <bit>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <limits>
#include <ranges>

namespace NVLib::Utility {

    /// An unsigned integer type, but not `bool`: shifting a signed integer is a source of bugs, so an `int` does not compile.
    template <typename T>
    concept UnsignedInteger = std::unsigned_integral<T> && !std::same_as<T, bool>;

    /// A field inside an integer: `count` bits from the bit `offset`, 0 being the lowest one.
    struct BitRange final {
        unsigned offset = 0;
        unsigned count = 0;
    };

    namespace detail {

        template <UnsignedInteger T>
        inline constexpr unsigned kBitCount = std::numeric_limits<T>::digits;

        /// The integer with the bit `index` alone.
        template <UnsignedInteger T>
        [[nodiscard]] constexpr T bitAt(unsigned index) noexcept
        {
            assert(index < kBitCount<T> && "the index is beyond the last bit of the integer");
            return static_cast<T>(T{1} << index);
        }

        /// Whether `range` holds in a `T`, without computing its end, which could overflow.
        template <UnsignedInteger T>
        [[nodiscard]] constexpr bool holds(BitRange range) noexcept
        {
            return range.offset <= kBitCount<T> && range.count <= kBitCount<T> - range.offset;
        }

        /// Walks over the indexes of the bits set: the state is the bits that are left, so the end is 0.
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
                _bits = static_cast<T>(_bits & (_bits - 1));   // without its lowest bit set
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
    /// By its index, 0 for the lowest one. The result is the new value, of the same type; the argument does not change:
    /// `mask = setBit(mask, 3)`. An index beyond the last bit is an `assert`. Counting the bits, rotating them, the powers of two
    /// and the byte order are in `<bit>`: `std::popcount()`, `std::rotl()`, `std::bit_ceil()`, `std::byteswap()`.
    /// @{

    /// Whether the bit `index` of `value` is set.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr bool hasBit(T value, unsigned index) noexcept
    {
        return (value & detail::bitAt<T>(index)) != 0;
    }

    /// `value` with the bit `index` set.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T setBit(T value, unsigned index) noexcept
    {
        return static_cast<T>(value | detail::bitAt<T>(index));
    }

    /// `value` with the bit `index` at 0.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T clearBit(T value, unsigned index) noexcept
    {
        return static_cast<T>(value & ~detail::bitAt<T>(index));
    }

    /// `value` with the bit `index` inverted.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T toggleBit(T value, unsigned index) noexcept
    {
        return static_cast<T>(value ^ detail::bitAt<T>(index));
    }

    /// @}

    /// @name A field of several bits
    /// To read and write the fields of a network header, a register or a compressed format. A range that goes past the end of the
    /// integer is an `assert`; one of 0 bits is valid, and empty.
    /// @{

    /// The integer whose `count` lowest bits are set: `lowBits<std::uint8_t>(3)` is `0b111`. From 0 to every bit of `T`.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T lowBits(unsigned count) noexcept
    {
        assert(count <= detail::kBitCount<T> && "lowBits(): more bits than the integer has");
        if (count == 0)
            return 0;   // the shift below would be by every bit, which is undefined
        return static_cast<T>(std::numeric_limits<T>::max() >> (detail::kBitCount<T> - count));
    }

    /// The field `range` of `value`: `extractBits(header, {.offset = 28, .count = 4})` is the version of an IPv4 header.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T extractBits(T value, BitRange range) noexcept
    {
        assert(detail::holds<T>(range) && "extractBits(): the range goes past the end of the integer");
        if (range.count == 0)
            return 0;
        return static_cast<T>((value >> range.offset) & lowBits<T>(range.count));
    }

    /// `value` with `field` in `range`, and the other bits as they were. A `field` that does not fit in the range is an `assert`.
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

    /// The indexes of the bits set, from the lowest: `setBits(0b1010u)` gives 1, 3. It jumps from one to the next, so it costs the
    /// number of bits set, not the size of `T`:
    /// ```cpp
    /// for (const unsigned component : setBits(entity.mask))
    ///     storages[component].remove(entity);
    /// ```
    /// The range holds a copy of `value`, and works in a pipeline: `setBits(mask) | std::views::transform(nameOf)`.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr std::ranges::subrange<detail::SetBitIterator<T>> setBits(T value) noexcept
    {
        return {detail::SetBitIterator<T>(value), detail::SetBitIterator<T>()};
    }
}
