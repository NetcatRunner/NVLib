/// @file
/// @brief Random identifiers with NVLib::Uuid: a file, a table of sessions, a reproducible test.

#include <NVLib/Uuid/Format.hpp>
#include <NVLib/Uuid/Type.hpp>
#include <NVLib/Uuid/V4.hpp>

#include <cstddef>
#include <cstdlib>
#include <format>
#include <print>
#include <random>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace Uuid = NVLib::Uuid;

int main()
{
    // The name of a file that no other machine gives: another one on each run.
    const std::string name = std::format("{}.dat", Uuid::generateV4());
    std::println("{} characters", name.size());   // 40 characters

    // The sessions of a server, by identifier.
    std::unordered_map<Uuid::Uuid, std::string_view> sessions;
    const Uuid::Uuid alice = Uuid::generateV4();
    sessions.emplace(alice, "Alice");
    sessions.emplace(Uuid::generateV4(), "Bob");
    std::println("{} of {}, version {}", sessions.at(alice), sessions.size(), alice.version());   // Alice of 2, version 4

    // A test: a fixed seed gives the same identifiers on each run, on every machine.
    constexpr unsigned kSeed = 42;
    std::mt19937_64 generator(kSeed);
    std::println("{}", Uuid::generateV4(generator));   // c151df7d-6ee5-42d6-a397-8fb9b92502a8
    std::println("{}", Uuid::generateV4(generator));   // c08c967f-0e5e-4b0a-a2e2-c43f8a1ad34e

    // A hundred thousand rows: the caller's generator is faster than the system.
    constexpr std::size_t kRows = 100'000;
    std::unordered_set<Uuid::Uuid> rows;
    rows.reserve(kRows);
    while (rows.size() < kRows)
        rows.insert(Uuid::generateV4(generator));
    std::println("{} rows", rows.size());   // 100000 rows

    return EXIT_SUCCESS;
}
