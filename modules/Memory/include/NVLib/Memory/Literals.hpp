/// @file
/// @brief Memory::Literals: sizes in powers of two, `64_KiB`, `4_MiB` and `1_GiB`.
#pragma once

#include <cstddef>
#include <limits>

namespace NVLib::Memory {

    namespace detail {

        /// Not `constexpr`: a size literal that calls it does not compile, and its name says why.
        void theSizeDoesNotFitInStdSizeT();

        inline constexpr std::size_t kKibibyte = 1024;

        /// `count` units of `unit` bytes.
        consteval std::size_t toBytes(unsigned long long count, std::size_t unit)
        {
            if (count > std::numeric_limits<std::size_t>::max() / unit)
                theSizeDoesNotFitInStdSizeT();
            return static_cast<std::size_t>(count) * unit;
        }
    }

    /// The size literals, in powers of two as their IEC names say: `1_KiB` is 1 024 bytes. They are `std::size_t`, for any
    /// size, and a size that does not fit does not compile.
    /// ```cpp
    /// using NVLib::Memory::Literals::operator""_MiB;
    /// Memory::Arena frame{4_MiB};
    /// ```
    namespace Literals {

        /// `count` kibibytes of 1 024 bytes.
        [[nodiscard]] consteval std::size_t operator""_KiB(unsigned long long count)
        {
            return detail::toBytes(count, detail::kKibibyte);
        }

        /// `count` mebibytes of 1 024 KiB.
        [[nodiscard]] consteval std::size_t operator""_MiB(unsigned long long count)
        {
            return detail::toBytes(count, detail::kKibibyte * detail::kKibibyte);
        }

        /// `count` gibibytes of 1 024 MiB.
        [[nodiscard]] consteval std::size_t operator""_GiB(unsigned long long count)
        {
            return detail::toBytes(count, detail::kKibibyte * detail::kKibibyte * detail::kKibibyte);
        }
    }
}
