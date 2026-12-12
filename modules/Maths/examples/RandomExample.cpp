/// @file
/// @brief Maths::Random, a seeded random number generator: the same seed gives the same output on every platform, from dice
/// to loot tables, normal spreads, directions and rotations.

#include <NVLib/Maths/Format.hpp>
#include <NVLib/Maths/Quaternion.hpp>
#include <NVLib/Maths/Random.hpp>
#include <NVLib/Maths/Vector.hpp>

#include <array>
#include <cstdint>
#include <cstdlib>
#include <print>
#include <string_view>

int main()
{
    namespace Maths = NVLib::Maths;

    // A fixed seed replays the same game: five rolls of a die.
    constexpr std::uint64_t kSeed = 2026;
    constexpr int kFaces = 6;
    Maths::Random random{kSeed};
    constexpr int kRolls = 5;
    for (int roll = 0; roll < kRolls; ++roll)
        std::print("{} ", random.uniform(1, kFaces));   // 6 1 4 3 3
    std::println("");

    // A spawn position in [0, 100) × [0, 50), and a critical hit one time in ten.
    constexpr double kWidth = 100.0;
    constexpr double kHeight = 50.0;
    constexpr double kCritical = 0.1;
    const double x = random.uniform(0.0, kWidth);
    const double y = random.uniform(0.0, kHeight);
    std::println("{:.2f} {:.2f} {}", x, y, random.chance(kCritical));   // 69.19 14.54 false

    // Shuffle a deck, then deal a random card from it.
    std::array<std::string_view, 4> deck{"ace", "king", "queen", "jack"};
    random.shuffle(deck);
    std::println("{} {} {} {}", deck[0], deck[1], deck[2], deck[3]);   // jack king queen ace
    std::println("{}", *random.pick(deck));                             // king

    // A loot table: common 70 %, rare 25 %, legendary 5 %. The weights need not add up to 100.
    constexpr std::array kLootWeights{70.0, 25.0, 5.0};
    constexpr std::array<std::string_view, 3> kLoot{"common", "rare", "legendary"};
    constexpr int kChests = 8;
    for (int chest = 0; chest < kChests; ++chest)
        std::print("{} ", kLoot.at(random.weightedIndex(kLootWeights).value_or(0)));
    std::println("");   // common common common common common rare common common

    // Heights with a normal spread: 175 cm on average, within 7 cm two times in three.
    constexpr double kMeanHeight = 175.0;
    constexpr double kHeightDeviation = 7.0;
    const double first = random.normal(kMeanHeight, kHeightDeviation);
    const double second = random.normal(kMeanHeight, kHeightDeviation);
    std::println("{:.1f} {:.1f}", first, second);   // 178.1 159.0

    // A shot lands in a disc of radius 2 around the aim, a spark flies in any direction, a rock falls in any orientation.
    constexpr double kSpread = 2.0;
    const Maths::Vector2d hit = random.insideUnitCircle<double>() * kSpread;
    const Maths::Vector3d spark = random.onUnitSphere<double>();
    const Maths::Quaterniond rock = random.rotation<double>();
    std::println("{:.3f}", hit);     // (-1.271, 0.591)
    std::println("{:.3f}", spark);   // (0.425, -0.899, -0.103)
    std::println("{:.3f}", rock);    // (0.784, -0.002, -0.530, -0.321)

    // A different sequence on each run, for when reproducibility does not matter: no output to compare here.
    Maths::Random unpredictable = Maths::Random::fromEntropy();
    static_cast<void>(unpredictable.uniform(1, kFaces));

    return EXIT_SUCCESS;
}
