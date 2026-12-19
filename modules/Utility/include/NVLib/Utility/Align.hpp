/// @file
/// @brief Rounding sizes, offsets and addresses to an alignment: alignUp(), alignDown(), paddingTo() and isAligned().
#pragma once

#include <NVLib/Utility/Bits.hpp>

#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace NVLib::Utility {

    namespace detail {

        /// `alignment - 1`: the bits below the alignment.
        template <UnsignedInteger T>
        [[nodiscard]] constexpr T alignmentMask(T alignment) noexcept
        {
            assert(std::has_single_bit(alignment) && "the alignment is not a power of two");
            return static_cast<T>(alignment - 1);
        }
    }

    /// @name Alignment
    /// The alignment is a power of two; 0 or another value is an `assert`. It takes the type of the value, so a 64-bit offset is
    /// never masked with 32 bits. For any multiple, `Maths::ceilDiv(value, multiple) * multiple`; for a pointer inside a buffer,
    /// `std::align()`.
    /// @{

    /// `value` rounded up to a multiple of `alignment`: `alignUp(13u, 8)` is 16, and an aligned value does not change. A result
    /// beyond the largest `T` is an `assert`: check a size that comes from outside first, with `paddingTo(value, a) <= max - value`.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T alignUp(T value, std::type_identity_t<T> alignment) noexcept
    {
        const T mask = detail::alignmentMask(alignment);
        assert(value <= static_cast<T>(std::numeric_limits<T>::max() & ~mask) && "alignUp(): the result is beyond the largest value");
        return static_cast<T>((value + mask) & ~mask);
    }

    /// `value` rounded down to a multiple of `alignment`: `alignDown(13u, 8)` is 8.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T alignDown(T value, std::type_identity_t<T> alignment) noexcept
    {
        return static_cast<T>(value & ~detail::alignmentMask(alignment));
    }

    /// What to add to `value` to align it: `paddingTo(13u, 8)` is 3, and 0 for an aligned value. It never overflows.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr T paddingTo(T value, std::type_identity_t<T> alignment) noexcept
    {
        const T mask = detail::alignmentMask(alignment);
        return static_cast<T>((alignment - (value & mask)) & mask);
    }

    /// Whether `value` is a multiple of `alignment`.
    template <UnsignedInteger T>
    [[nodiscard]] constexpr bool isAligned(T value, std::type_identity_t<T> alignment) noexcept
    {
        return (value & detail::alignmentMask(alignment)) == 0;
    }

    /// Whether the address `pointer` is a multiple of `alignment`: `isAligned(data, 32)` before an aligned SIMD load.
    [[nodiscard]] inline bool isAligned(const void* pointer, std::size_t alignment) noexcept
    {
        return isAligned(std::bit_cast<std::uintptr_t>(pointer), alignment);
    }

    /// @}
}
