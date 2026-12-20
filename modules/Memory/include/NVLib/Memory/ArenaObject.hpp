/// @file
/// @brief Memory::ArenaObject: the types an arena can forget, whose destructor does nothing.
#pragma once

#include <type_traits>

namespace NVLib::Memory {

    /// A type that an arena can forget: its destructor does nothing. The allocators of NVLib::Memory create only these,
    /// since they free their memory without calling any destructor: `int`, an aggregate of numbers, a `std::string_view`,
    /// but not a `std::string` or a reference.
    template <typename T>
    concept ArenaObject = std::is_trivially_destructible_v<T> && !std::is_reference_v<T>;
}
