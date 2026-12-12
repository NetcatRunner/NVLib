/// @file
/// @brief Maths::Box, an axis-aligned box: hit tests, overlaps, intersections and bounding boxes.

#include <NVLib/Maths/Box.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <cstdlib>
#include <optional>
#include <print>
#include <vector>

int main()
{
    namespace Maths = NVLib::Maths;

    // A hit test: is the mouse on the button? The borders count.
    constexpr Maths::Box2i kButton{{100, 50}, {200, 80}};
    constexpr Maths::Vector2i kOnTheEdge{200, 60};
    constexpr Maths::Vector2i kJustOutside{201, 60};
    std::println("{} {}", Maths::contains(kButton, kOnTheEdge), Maths::contains(kButton, kJustOutside));   // true false

    // Culling: draw a sprite only if it overlaps the screen; the visible part is their intersection.
    constexpr Maths::Box2i kScreen{{0, 0}, {1920, 1080}};
    constexpr Maths::Box2i kSprite{{1900, 1000}, {1964, 1064}};
    std::println("{}", Maths::intersects(kScreen, kSprite));   // true
    if (const std::optional<Maths::Box2i> visible = Maths::intersection(kScreen, kSprite)) {
        const Maths::Vector2i size = Maths::size(*visible);
        std::println("{} x {}", size.x(), size.y());   // 20 x 64
    }

    // The bounding box of a set of points, its size and its center.
    const std::vector<Maths::Vector2d> points{{1.5, -2.0}, {4.0, 3.0}, {-0.5, 1.0}};
    if (const std::optional<Maths::Box2d> bounds = Maths::boundingBox(points)) {
        const Maths::Vector2d center = Maths::center(*bounds);
        std::println("({}, {}) -> ({}, {}), center ({}, {})", bounds->min.x(), bounds->min.y(), bounds->max.x(), bounds->max.y(),
                     center.x(), center.y());   // (-0.5, -2) -> (4, 3), center (1.75, 0.5)
    }

    // Grow a box object by object: start from the empty box, which merged() treats as nothing.
    Maths::Box2i level = Maths::Box2i::empty();
    std::println("{}", Maths::isEmpty(level));   // true
    level = Maths::merged(level, kButton);
    constexpr Maths::Vector2i kSpawnPoint{0, 300};
    level = Maths::expanded(level, kSpawnPoint);
    std::println("({}, {}) -> ({}, {})", level.min.x(), level.min.y(), level.max.x(), level.max.y());   // (0, 50) -> (200, 300)

    // Everything works at compile time.
    static_assert(Maths::contains(kScreen, Maths::center(kScreen)) && !Maths::contains(kScreen, kSprite));

    return EXIT_SUCCESS;
}
