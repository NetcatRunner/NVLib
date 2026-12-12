/// @file
/// @brief Maths formatting: print vectors, matrices, boxes and quaternions with std::println and std::format.

#include <NVLib/Maths/Box.hpp>
#include <NVLib/Maths/Constants.hpp>
#include <NVLib/Maths/Format.hpp>
#include <NVLib/Maths/Quaternion.hpp>
#include <NVLib/Maths/Transform.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <cstdlib>
#include <format>
#include <optional>
#include <print>
#include <string>

int main()
{
    namespace Maths = NVLib::Maths;

    // A vector as it is, then with 2 decimals: the format spec applies to each component.
    constexpr Maths::Vector3d kPosition{1.5, -2, 0.25};
    std::println("{}", kPosition);       // (1.5, -2, 0.25)
    std::println("{:.2f}", kPosition);   // (1.50, -2.00, 0.25)

    // In a sentence, with other arguments.
    constexpr Maths::Vector2i kCell{12, 7};
    constexpr Maths::Vector2d kHeading{0.6, 0.8};
    std::println("player at {} heading {:.1f}", kCell, kHeading);   // player at (12, 7) heading (0.6, 0.8)

    // A matrix, row by row: a width aligns its columns.
    constexpr Maths::Vector2d kFactors{2, 0.5};
    std::println("{:4.1f}", Maths::scaling(kFactors));   // [[ 2.0,  0.0,  0.0], [ 0.0,  0.5,  0.0], [ 0.0,  0.0,  1.0]]

    // A box as its two corners; the empty box goes from +∞ to -∞.
    constexpr Maths::Box2i kScreen{.min = {0, 0}, .max = {1920, 1080}};
    std::println("{}", kScreen);                 // [(0, 0), (1920, 1080)]
    std::println("{}", Maths::Box2f::empty());   // [(inf, inf), (-inf, -inf)]

    // A quaternion as (w, x, y, z): a quarter turn around z.
    const std::optional<Maths::Quaterniond> quarterTurn = Maths::fromAxisAngle(Maths::Vector3d{0, 0, 1}, Maths::kHalfPi<double>);
    if (!quarterTurn)
        return EXIT_FAILURE;
    std::println("{:.4f}", *quarterTurn);   // (0.7071, 0.0000, 0.0000, 0.7071)

    // Into a string, as for any other type: here in hexadecimal.
    constexpr Maths::Vector2u kColors{255, 16};
    const std::string text = std::format("{:#x}", kColors);
    std::println("{}", text);   // (0xff, 0x10)

    return EXIT_SUCCESS;
}
