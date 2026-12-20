/// @file
/// @brief Sizes in powers of two, checked at compile time, with NVLib::Memory::Literals.

#include <NVLib/Memory/Literals.hpp>

#include <cstddef>
#include <cstdlib>
#include <print>
#include <vector>

using NVLib::Memory::Literals::operator""_GiB;
using NVLib::Memory::Literals::operator""_KiB;
using NVLib::Memory::Literals::operator""_MiB;

int main()
{
    // Each unit is 1 024 times the previous one.
    std::println("{} {} {}", 1_KiB, 1_MiB, 1_GiB);   // 1024 1048576 1073741824

    // A size is a std::size_t, for any size.
    const std::vector<std::byte> buffer(64_KiB);
    std::println("{} bytes", buffer.size());   // 65536 bytes

    // A size that does not fit in std::size_t does not compile: 17179869184_GiB is 2^64 bytes.

    return EXIT_SUCCESS;
}
