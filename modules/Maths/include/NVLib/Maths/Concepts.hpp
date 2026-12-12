/// @file
/// @brief The concepts that constrain the templates of NVLib::Maths.
#pragma once

#include <concepts>
#include <type_traits>

namespace NVLib::Maths {

    /// @name Concepts
    /// `bool` is never a number here: `true + true` is valid C++, but never what a maths function means.
    /// `char` and the other character types are integers, as for `std::integral`; references, pointers and enumerations are not numbers.
    /// @{

    /// An integer type, signed or unsigned, cv-qualified or not, but not `bool`: `Integer<char>` is true, `Integer<bool>` is false.
    template <typename T>
    concept Integer = std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>;

    /// An integer or a floating-point type, but not `bool`: the types of `std::is_arithmetic`, without `bool`.
    /// Integer does not subsume it: an integer argument makes `f(Integer auto)` and `f(Arithmetic auto)` ambiguous.
    template <typename T>
    concept Arithmetic = std::is_arithmetic_v<T> && !std::same_as<std::remove_cv_t<T>, bool>;

    /// @}
}
