/// @file
/// @brief One hash from several values, for a key made of several fields, and Hash::mix(), which spreads an integer.
#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <ranges>

namespace NVLib::Hash {

    /// @name Combining hashes
    /// The same value on every platform, at compile time and at run time, and in every version of NVLib: it can be stored.
    /// @warning Not cryptographic: mix() can be undone, and collisions are easy to build.
    /// @{

    /// Spreads the bits of `value`: one bit changed in it changes about half of the result. Two values never give the same
    /// result, and `mix(0)` is 0. It is the last step of [SplitMix64](https://prng.di.unimi.it/splitmix64.c), for an integer
    /// key or a seed: `mix(worldSeed + chunkIndex)`.
    [[nodiscard]] constexpr std::uint64_t mix(std::uint64_t value) noexcept
    {
        constexpr std::uint64_t kFirstMultiplier = 0xbf58476d1ce4e5b9;
        constexpr std::uint64_t kSecondMultiplier = 0x94d049bb133111eb;
        constexpr int kFirstShift = 30;
        constexpr int kSecondShift = 27;
        constexpr int kLastShift = 31;

        value = (value ^ (value >> kFirstShift)) * kFirstMultiplier;
        value = (value ^ (value >> kSecondShift)) * kSecondMultiplier;
        return value ^ (value >> kLastShift);
    }

    /// One hash from two hashes or integers, where the order counts: `hashCombine(fnv1a(name), size)`. Two zeros do not give 0.
    [[nodiscard]] constexpr std::uint64_t hashCombine(std::uint64_t first, std::uint64_t second) noexcept
    {
        constexpr std::uint64_t kIncrement = 0x9e3779b97f4a7c15;   // the one of SplitMix64: without it, two zeros give 0
        return mix(mix(first) + kIncrement + second);
    }

    /// @}

    /// A type that `std::hash` accepts: a number, an enum, a pointer, a `std::string`, or a type with its own `std::hash`.
    template <typename T>
    concept Hashable = requires(const T& value) {
        { std::hash<T>{}(value) } -> std::convertible_to<std::size_t>;
    };

    /// @name Hashing several values
    /// Through the `std::hash` of each value, combined in order with hashCombine(), to write the `std::hash` of a type:
    /// ```cpp
    /// template <>
    /// struct std::hash<Tile> {
    ///     std::size_t operator()(const Tile& tile) const noexcept { return NVLib::Hash::hashValues(tile.x, tile.y); }
    /// };
    /// ```
    /// @warning Never store or send the result: `std::hash` changes with the standard library. For a stable value, combine
    /// fnv1a(), wyhash() and integers with hashCombine().
    /// @warning `std::hash` reads a `const char*` as an address, not as text: pass a `std::string_view`.
    /// @{

    /// The hash of one or several values, such as the fields that `operator==` compares.
    template <Hashable First, Hashable... Others>
    [[nodiscard]] constexpr std::size_t hashValues(const First& first, const Others&... others)
    {
        std::uint64_t hash = std::hash<First>{}(first);
        if constexpr (sizeof...(Others) == 0)
            hash = mix(hash);
        else
            ((hash = hashCombine(hash, std::hash<Others>{}(others))), ...);
        return static_cast<std::size_t>(hash);
    }

    /// The hash of the elements of `range` and of their number, whatever the container: a `std::vector` and a `std::list` of
    /// the same elements agree. An empty range has a hash too, which is not 0.
    template <std::ranges::input_range R>
        requires Hashable<std::ranges::range_value_t<R>>
    [[nodiscard]] constexpr std::size_t hashRange(R&& range)   // NOLINT(cppcoreguidelines-missing-std-forward): only iterated
    {
        std::uint64_t hash = 0;
        std::uint64_t count = 0;
        for (const auto& element : range) {
            hash = hashCombine(hash, std::hash<std::ranges::range_value_t<R>>{}(element));
            ++count;
        }
        return static_cast<std::size_t>(hashCombine(hash, count));
    }

    /// @}
}
