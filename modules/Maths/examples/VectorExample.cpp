/// @file
/// @brief Maths::Vector, a fixed-size vector: arithmetic, dot and cross products, lengths, normalization, angles, reflections.

#include <NVLib/Maths/Constants.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <cstdlib>
#include <optional>
#include <print>

int main()
{
    namespace Maths = NVLib::Maths;

    // A ball moves by its velocity times the elapsed time, then bounces off the floor, whose normal points up.
    constexpr Maths::Vector2d kFloorNormal{0.0, 1.0};
    constexpr double kDeltaTime = 0.5;
    constexpr Maths::Vector2d kStart{1.0, 2.0};
    constexpr Maths::Vector2d kThrow{4.0, -6.0};
    Maths::Vector2d position = kStart;
    Maths::Vector2d velocity = kThrow;
    position += velocity * kDeltaTime;
    velocity = Maths::reflect(velocity, kFloorNormal);
    std::println("{} {} -> {} {}", position.x(), position.y(), velocity.x(), velocity.y());   // 3 -1 -> 4 6

    // The distance to a target, and the direction to it as a unit vector; there is none when the target is here.
    const Maths::Vector2d target{6.0, 3.0};
    std::println("{}", Maths::distance(position, target));   // 5
    if (const std::optional<Maths::Vector2d> direction = Maths::normalized(target - position))
        std::println("{} {}", direction->x(), direction->y());   // 0.6 0.8
    std::println("{}", Maths::normalized(target - target).has_value());   // false

    // The normal of a triangle by the cross product, and whether a 2D turn is to the left.
    constexpr Maths::Vector3i kA{0, 0, 0};
    constexpr Maths::Vector3i kB{2, 0, 0};
    constexpr Maths::Vector3i kC{0, 3, 0};
    const Maths::Vector3i normal = Maths::cross(kB - kA, kC - kA);
    std::println("{} {} {}", normal.x(), normal.y(), normal.z());   // 0 0 6
    std::println("{}", Maths::cross(Maths::Vector2i{1, 0}, Maths::Vector2i{1, 1}) > 0);   // true

    // The angle between two directions, in degrees.
    const double radians = Maths::angle(Maths::Vector3d{1.0, 0.0, 0.0}, Maths::Vector3d{1.0, 1.0, 0.0});
    std::println("{:.1f}", radians * Maths::kDegreesPerRadian<double>);   // 45.0

    // Integer pixels to floating-point coordinates and back; the cast truncates.
    const Maths::Vector2d half = Maths::vectorCast<double>(Maths::Vector2i{5, 3}) / 2.0;
    const Maths::Vector2i pixel = Maths::vectorCast<int>(half);
    std::println("{} {} -> {} {}", half.x(), half.y(), pixel.x(), pixel.y());   // 2.5 1.5 -> 2 1

    // Deduced from the components, compared exactly with == or within a tolerance with approxEqual().
    constexpr double kTenth = 0.1;
    constexpr double kFifth = 0.2;
    constexpr double kThreeTenths = 0.3;
    constexpr Maths::Vector kExpected{kThreeTenths, 1.0};
    const Maths::Vector sum{kTenth + kFifth, 1.0};
    std::println("{} {}", sum == kExpected, Maths::approxEqual(sum, kExpected));   // false true

    // Everything but the square roots works at compile time.
    static_assert(Maths::dot(kB, kC) == 0 && Maths::lengthSquared(kB) == 4);

    return EXIT_SUCCESS;
}
