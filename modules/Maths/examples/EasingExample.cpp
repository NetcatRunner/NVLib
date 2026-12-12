/// @file
/// @brief Maths::ease(): shape an animation with an easing curve, from a sliding menu to a bouncing ball.

#include <NVLib/Maths/Easing.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <print>

int main()
{
    namespace Maths = NVLib::Maths;

    // The progress of a transition at half time: In starts slowly, Out ends slowly.
    constexpr double kHalfTime = 0.5;
    std::println("{} {}", Maths::ease(Maths::Easing::InQuad, kHalfTime), Maths::ease(Maths::Easing::OutQuad, kHalfTime));   // 0.25 0.75

    // A menu slides in from x = -200 to x = 0 in 300 ms, fast then gently: OutCubic, drawn every 75 ms.
    // The time is clamped, so a frame drawn late, at 375 ms, stays at the end.
    constexpr double kFrom = -200;
    constexpr double kTo = 0;
    constexpr double kDuration = 300;
    constexpr double kFrameTime = 75;
    constexpr int kFrames = 6;
    for (int frame = 0; frame < kFrames; ++frame) {
        const double progress = Maths::ease(Maths::Easing::OutCubic, frame * kFrameTime / kDuration);
        std::print("{:.1f} ", std::lerp(kFrom, kTo, progress));
    }
    std::println();   // -200.0 -84.4 -25.0 -3.1 0.0 0.0

    // A button pops up: OutBack grows past its full size, up to 110 % at 58 % of the time, then settles.
    constexpr std::array kPopTimes{0.25, 0.58, 0.8, 1.0};
    for (const double t : kPopTimes)
        std::print("{:.3f} ", Maths::ease(Maths::Easing::OutBack, t));
    std::println();   // 0.817 1.100 1.046 1.000

    // A ball dropped from 1 m: OutBounce is its fall, so its height is 1 minus it. The fall lasts 1 / 2.75 of the time,
    // then each bounce half as long as the previous one: at their tops, 1.5, 2.25 and 2.625 falls in, the ball is
    // at a quarter of the previous height, 25 cm, then 6 cm, then 2 cm.
    constexpr double kFallsPerTime = 2.75;
    constexpr std::array kBounceTops{1.5, 2.25, 2.625};
    for (const double top : kBounceTops)
        std::print("{:.2f} ", 1 - Maths::ease(Maths::Easing::OutBounce, top / kFallsPerTime));
    std::println();   // 0.25 0.06 0.02

    // A point moves along a segment: the curve shapes the speed, lerp() the path. A quarter of the time in, InOutSine
    // has covered 15 % of the way.
    constexpr Maths::Vector2d kStart{0, 0};
    constexpr Maths::Vector2d kEnd{100, 50};
    constexpr double kQuarterTime = 0.25;
    const Maths::Vector2d point = Maths::lerp(kStart, kEnd, Maths::ease(Maths::Easing::InOutSine, kQuarterTime));
    std::println("({:.2f}, {:.2f})", point.x(), point.y());   // (14.64, 7.32)

    // The curve read from a configuration file, as a byte: a value that is no curve behaves as Linear.
    constexpr std::uint8_t kFromFile = 99;
    constexpr double kSomeTime = 0.3;
    std::println("{}", Maths::ease(static_cast<Maths::Easing>(kFromFile), kSomeTime));   // 0.3

    return EXIT_SUCCESS;
}
