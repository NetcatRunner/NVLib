/// @file
/// @brief The transforms of NVLib::Maths: move, turn and scale objects, place a camera, and project to the screen.

#include <NVLib/Maths/Angle.hpp>
#include <NVLib/Maths/Matrix.hpp>
#include <NVLib/Maths/Transform.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <cstdlib>
#include <optional>
#include <print>

int main()
{
    namespace Maths = NVLib::Maths;

    // A 2D sprite: scaled by 2, turned a quarter, then moved to (100, 50). The rightmost matrix applies first.
    constexpr Maths::Vector2d kPosition{100, 50};
    constexpr Maths::Vector2d kScale{2, 2};
    constexpr double kQuarterTurn = 90.0;
    const Maths::Matrix3d sprite = Maths::translation(kPosition) * Maths::rotation(Maths::toRadians(kQuarterTurn)) * Maths::scaling(kScale);
    if (const std::optional<Maths::Vector2d> corner = Maths::transformPoint(sprite, Maths::Vector2d{1, 0}))
        std::println("({:.1f}, {:.1f})", corner->x(), corner->y());   // (100.0, 52.0)

    // A direction ignores the translation: the sprite's "forward" after the same transform.
    const Maths::Vector2d forward = Maths::transformDirection(sprite, Maths::Vector2d{1, 0});
    std::println("({:.1f}, {:.1f})", forward.x(), forward.y());   // (0.0, 2.0)

    // Turn around any axis; the zero axis has no rotation.
    const std::optional<Maths::Matrix4d> spin = Maths::rotation(Maths::Vector3d{0, 0, 1}, Maths::toRadians(kQuarterTurn));
    std::println("{} {}", spin.has_value(), Maths::rotation(Maths::Vector3d{}, 1.0).has_value());   // true false

    // A camera at (0, 2, 10) looking at the origin, and a 60° perspective for a 16:9 screen, in OpenGL's depth range.
    constexpr Maths::Vector3d kEye{0, 2, 10};
    constexpr Maths::Vector3d kUp{0, 1, 0};
    constexpr double kFieldOfView = 60.0;
    constexpr double kAspect = 16.0 / 9.0;
    constexpr double kNear = 0.1;
    constexpr double kFar = 100.0;
    const std::optional<Maths::Matrix4d> view = Maths::lookAt(kEye, Maths::Vector3d{}, kUp);
    const std::optional<Maths::Matrix4d> projection = Maths::perspective(
        Maths::Perspective<double>{.fovY = Maths::toRadians(kFieldOfView), .aspect = kAspect, .nearPlane = kNear, .farPlane = kFar});
    if (view && projection) {
        // The origin, which the camera looks at, lands in the middle of the screen.
        const Maths::Matrix4d viewProjection = *projection * *view;
        if (const std::optional<Maths::Vector3d> clip = Maths::transformPoint(viewProjection, Maths::Vector3d{}))
            std::println("({:.1f}, {:.1f}) depth {:.4f}", clip->x(), clip->y(), clip->z());   // (0.0, 0.0) depth 0.9824
    }

    // Impossible parameters give std::nullopt instead of a matrix full of infinities.
    std::println("{}", Maths::perspective(Maths::Perspective<double>{.fovY = 0, .aspect = kAspect, .nearPlane = kNear, .farPlane = kFar})
                           .has_value());   // false

    // The affine transforms work at compile time.
    static_assert(Maths::transformPoint(Maths::translation(kEye), Maths::Vector3d{}) == kEye);

    return EXIT_SUCCESS;
}
