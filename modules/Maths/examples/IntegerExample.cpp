/// @file
/// @brief Exact integer functions of NVLib::Maths: primality, square root, power, factorial, binomial.

#include <NVLib/Maths/Integer.hpp>

#include <cstdint>
#include <cstdlib>
#include <limits>
#include <optional>
#include <print>

int main()
{
    namespace Maths = NVLib::Maths;

    // The primes below 30.
    constexpr int kLimit = 30;
    for (int value = 0; value < kLimit; ++value)
        if (Maths::isPrime(value))
            std::print("{} ", value);   // 2 3 5 7 11 13 17 19 23 29
    std::println("");

    // The side of the largest square grid that 1000 tiles can fill, exactly, where (int)std::sqrt() may be one off.
    constexpr int kTiles = 1000;
    std::println("{}", Maths::isqrt(kTiles));   // 31
    std::println("{}", Maths::isqrt(std::numeric_limits<std::uint64_t>::max()));   // 4294967295

    // Powers that report an overflow instead of wrapping: 2^31 does not fit in an int.
    constexpr unsigned kExponent = 31;
    const std::optional<int> power = Maths::ipow(2, kExponent);
    std::println("{}", power.has_value());   // false

    // The number of draws of a 6-of-49 lottery, and 20!, the largest factorial of a std::uint64_t.
    constexpr unsigned kBalls = 49;
    constexpr unsigned kDrawn = 6;
    constexpr unsigned kTwenty = 20;
    std::println("{} {}", Maths::binomial(kBalls, kDrawn).value_or(0), Maths::factorial(kTwenty).value_or(0));   // 13983816 2432902008176640000

    // Everything works at compile time.
    static_assert(Maths::isPrime(kLimit - 1) && !Maths::ipow(2, kExponent));

    return EXIT_SUCCESS;
}
