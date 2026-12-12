#include <NVLib/Maths/Concepts.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <string>

namespace Maths = NVLib::Maths;

namespace {

    enum class Colour : std::uint8_t { Red };

    /// A function template constrained like those of NVLib::Maths: it accepts numbers only.
    constexpr auto square(Maths::Arithmetic auto value) { return value * value; }

    /// Whether square() accepts a `T`.
    template <typename T>
    concept HasSquare = requires(T value) { square(value); };

}

// ── Integer ─────────────────────────────────────────────────────────────────────────────────────

static_assert(Maths::Integer<int> && Maths::Integer<unsigned> && Maths::Integer<std::int64_t> && Maths::Integer<std::size_t>);
static_assert(Maths::Integer<char> && Maths::Integer<signed char> && Maths::Integer<unsigned char> && Maths::Integer<char8_t>);
static_assert(Maths::Integer<const int> && Maths::Integer<volatile long> && Maths::Integer<const volatile short>);
static_assert(!Maths::Integer<bool> && !Maths::Integer<const bool> && !Maths::Integer<volatile bool>);
static_assert(!Maths::Integer<float> && !Maths::Integer<double> && !Maths::Integer<long double>);
static_assert(!Maths::Integer<int&> && !Maths::Integer<int*> && !Maths::Integer<Colour> && !Maths::Integer<std::byte>);

// ── Arithmetic ──────────────────────────────────────────────────────────────────────────────────

static_assert(Maths::Arithmetic<int> && Maths::Arithmetic<double> && !Maths::Arithmetic<bool>);
static_assert(Maths::Arithmetic<char> && Maths::Arithmetic<std::uint8_t> && Maths::Arithmetic<float> && Maths::Arithmetic<long double>);
static_assert(Maths::Arithmetic<const double> && Maths::Arithmetic<volatile unsigned>);
static_assert(!Maths::Arithmetic<const bool> && !Maths::Arithmetic<double&> && !Maths::Arithmetic<const int*>);
static_assert(!Maths::Arithmetic<Colour> && !Maths::Arithmetic<std::byte> && !Maths::Arithmetic<std::string> && !Maths::Arithmetic<void>);

// ── A constrained template ──────────────────────────────────────────────────────────────────────

static_assert(square(2) == 4 && square(-2) == 4 && square(-1.0F) == 1.0F);
static_assert(HasSquare<int> && HasSquare<char> && HasSquare<double> && HasSquare<const long>);
static_assert(!HasSquare<bool> && !HasSquare<Colour> && !HasSquare<std::byte> && !HasSquare<std::string>);

TEST(MathsConceptsTests, ConstrainedTemplateTakesIntegersAndFloatingPoint)
{
    EXPECT_EQ(square(-2), 4);
    EXPECT_EQ(square(std::int64_t{-1}), 1);
    EXPECT_EQ(square(-1.0), 1.0);
    EXPECT_EQ(square(1.0L), 1.0L);
}

TEST(MathsConceptsTests, CharactersAreIntegers)
{
    EXPECT_TRUE(Maths::Integer<char>);
    EXPECT_TRUE(Maths::Integer<char8_t>);
    EXPECT_TRUE(Maths::Arithmetic<unsigned char>);
}

TEST(MathsConceptsTests, BoolIsNotANumber)
{
    EXPECT_FALSE(Maths::Integer<bool>);
    EXPECT_FALSE(Maths::Arithmetic<bool>);
    EXPECT_FALSE(Maths::Arithmetic<const bool>);
    EXPECT_FALSE(HasSquare<bool>);
}
