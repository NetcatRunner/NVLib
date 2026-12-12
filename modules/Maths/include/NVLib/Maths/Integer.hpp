/// @file
/// @brief Classic integer functions, exact and without overflow: primality, square root, power, factorial, binomial.
#pragma once

#include <NVLib/Maths/Checked.hpp>
#include <NVLib/Maths/Concepts.hpp>

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <numeric>
#include <optional>
#include <type_traits>

namespace NVLib::Maths {

    /// @name Integer functions
    /// Exact, without going through `double`, and `std::nullopt` instead of a silent overflow.
    /// @{

    /// Whether `value` is prime: `isPrime(97)` is true, `isPrime(91)` is false. 0, 1 and negative values are not prime.
    /// @warning Trial division, O(√n): fast up to about 10¹², but seconds for a 64-bit prime.
    template <Integer T>
    [[nodiscard]] constexpr bool isPrime(T value) noexcept
    {
        if (value < 2)
            return false;
        using Unsigned = std::common_type_t<std::make_unsigned_t<T>, unsigned>;   // no promotion of small types in the loop
        constexpr Unsigned kWheel = 6;                                              // a prime above 3 is 6k ± 1
        const auto n = static_cast<Unsigned>(static_cast<std::make_unsigned_t<T>>(value));   // value >= 0 here
        if (n < 4)
            return true;
        if (n % 2 == 0 || n % 3 == 0)
            return false;
        for (Unsigned i = kWheel - 1; i <= n / i; i += kWheel)   // i * i <= n, without overflow
            if (n % i == 0 || n % (i + 2) == 0)
                return false;
        return true;
    }

    /// ⌊√value⌋, exact for every value: `isqrt(15)` is 3, `isqrt(16)` is 4. A negative value is an `assert`.
    template <Integer T>
    [[nodiscard]] constexpr T isqrt(T value) noexcept
    {
        if constexpr (std::is_signed_v<T>)
            assert(value >= 0 && "isqrt(): the value must not be negative");
        using Unsigned = std::common_type_t<std::make_unsigned_t<T>, unsigned>;
        const auto n = static_cast<Unsigned>(static_cast<std::make_unsigned_t<T>>(value));   // value >= 0 here
        if (n < 2)
            return value;
        // Newton's method from a power of 2 above √n: it decreases to ⌊√n⌋, and root + n / root stays far from overflow.
        auto root = static_cast<Unsigned>(Unsigned{1} << ((std::bit_width(n) + 1) / 2));
        for (;;) {
            const Unsigned next = (root + (n / root)) / 2;
            if (next >= root)
                return static_cast<T>(root);
            root = next;
        }
    }

    /// `base` to the power `exponent`, or `std::nullopt` when it does not fit in `T`: `ipow(-2, 3)` is -8, `ipow(0, 0)` is 1.
    template <Integer T>
    [[nodiscard]] constexpr std::optional<T> ipow(T base, unsigned exponent) noexcept
    {
        T result = 1;
        for (;;) {   // exponentiation by squaring: O(log exponent)
            if ((exponent & 1U) != 0) {
                const std::optional<T> product = checkedMul(result, base);
                if (!product)
                    return std::nullopt;
                result = *product;
            }
            exponent >>= 1U;
            if (exponent == 0)
                return result;
            const std::optional<T> square = checkedMul(base, base);   // needed: the result will be a multiple of it
            if (!square)
                return std::nullopt;
            base = *square;
        }
    }

    /// n!, or `std::nullopt` when it does not fit in `T`: `factorial(20)` fits in `std::uint64_t`, `factorial(21)` does not.
    template <Integer T = std::uint64_t>
    [[nodiscard]] constexpr std::optional<T> factorial(unsigned n) noexcept
    {
        std::uintmax_t result = 1;
        for (unsigned i = 2; i <= n; ++i) {
            const std::optional<std::uintmax_t> product = checkedMul(result, std::uintmax_t{i});
            if (!product)
                return std::nullopt;
            result = *product;
        }
        return narrow<T>(result);
    }

    /// The number of ways to choose `k` items among `n`, or `std::nullopt` when it does not fit in `T`: `binomial(5, 2)` is 10.
    /// 0 when `k > n`; no intermediate overflow: `binomial(67, 33)` is exact in `std::uint64_t`.
    template <Integer T = std::uint64_t>
    [[nodiscard]] constexpr std::optional<T> binomial(unsigned n, unsigned k) noexcept
    {
        if (k > n)
            return T{0};
        k = std::min(k, n - k);
        std::uintmax_t result = 1;
        for (unsigned i = 1; i <= k; ++i) {
            // result * (n - k + i) / i, simplified by gcd(result, i) first: what is left of i divides n - k + i.
            const std::uintmax_t divisor = std::gcd(result, std::uintmax_t{i});
            const std::optional<std::uintmax_t> next = checkedMul(result / divisor, (n - k + i) / (i / divisor));
            if (!next)
                return std::nullopt;
            result = *next;
        }
        return narrow<T>(result);
    }

    /// @}
}
