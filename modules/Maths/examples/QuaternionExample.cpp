/// @file
/// @brief Maths::Quaternion: build rotations, compose them, turn vectors, interpolate smoothly and convert to matrices.

#include <NVLib/Maths/Angle.hpp>
#include <NVLib/Maths/Matrix.hpp>
#include <NVLib/Maths/Quaternion.hpp>
#include <NVLib/Maths/Transform.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <cstdlib>
#include <optional>
#include <print>

int main()
{
    namespace Maths = NVLib::Maths;

    // A quarter turn around the vertical axis: the x axis turns into -z (right-handed, y up).
    constexpr Maths::Vector3d kUp{0, 1, 0};
    constexpr double kQuarterTurn = 90.0;
    const std::optional<Maths::Quaterniond> yaw = Maths::fromAxisAngle(kUp, Maths::toRadians(kQuarterTurn));
    if (!yaw)
        return EXIT_FAILURE;
    const Maths::Vector3d turned = Maths::rotate(*yaw, Maths::Vector3d{1, 0, 0});
    std::println("({:.1f}, {:.1f}, {:.1f})", turned.x(), turned.y(), turned.z());   // (0.0, 0.0, -1.0)

    // Compose: the right one applies first. Two quarter turns make a half turn, which sends x to -x.
    const Maths::Quaterniond halfTurn = *yaw * *yaw;
    std::println("{:.1f}", Maths::rotate(halfTurn, Maths::Vector3d{1, 0, 0}).x());   // -1.0

    // Smoothly from no rotation to the quarter turn: a third of the way is 30°, at a constant speed.
    constexpr double kThird = 1.0 / 3.0;
    const Maths::Quaterniond third = Maths::slerp(Maths::Quaterniond{}, *yaw, kThird);
    const Maths::Vector3d partway = Maths::rotate(third, Maths::Vector3d{1, 0, 0});
    std::println("({:.3f}, {:.3f}, {:.3f})", partway.x(), partway.y(), partway.z());   // (0.866, 0.000, -0.500)

    // q and -q are the same rotation: approxEqual() tells them apart, sameRotation() does not.
    std::println("{} {}", Maths::approxEqual(*yaw, -*yaw), Maths::sameRotation(*yaw, -*yaw));   // false true

    // As a matrix, to compose with a translation: turn, then move up by 2.
    const Maths::Matrix4d pose = Maths::translation(kUp * 2.0) * Maths::rotation(*yaw);
    if (const std::optional<Maths::Vector3d> point = Maths::transformPoint(pose, Maths::Vector3d{1, 0, 0}))
        std::println("({:.1f}, {:.1f}, {:.1f})", point->x(), point->y(), point->z());   // (0.0, 2.0, -1.0)

    // Degenerate inputs give std::nullopt: there is no rotation around the zero axis.
    std::println("{}", Maths::fromAxisAngle(Maths::Vector3d{}, 1.0).has_value());   // false

    // Composition works at compile time: i × j = k.
    static_assert(Maths::Quaterniond{0, 1, 0, 0} * Maths::Quaterniond{0, 0, 1, 0} == Maths::Quaterniond{0, 0, 0, 1});

    return EXIT_SUCCESS;
}
