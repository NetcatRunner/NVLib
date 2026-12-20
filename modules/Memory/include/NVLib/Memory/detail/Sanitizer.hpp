/// @file
/// @brief Internal to NVLib::Memory, not part of its API: the poisoning of freed memory under AddressSanitizer.
#pragma once

#include <cstddef>
#include <span>

// GCC and MSVC define __SANITIZE_ADDRESS__; Clang reports AddressSanitizer through __has_feature.
#if defined(__SANITIZE_ADDRESS__)
#  define NVLIB_MEMORY_ADDRESS_SANITIZER
#elif defined(__has_feature)
#  if __has_feature(address_sanitizer)
#    define NVLIB_MEMORY_ADDRESS_SANITIZER
#  endif
#endif

#ifdef NVLIB_MEMORY_ADDRESS_SANITIZER
#  include <sanitizer/asan_interface.h>
#endif

namespace NVLib::Memory::detail {

    /// Marks `bytes` as freed for AddressSanitizer; does nothing without it.
    inline void poison([[maybe_unused]] std::span<const std::byte> bytes) noexcept
    {
#ifdef NVLIB_MEMORY_ADDRESS_SANITIZER
        __asan_poison_memory_region(bytes.data(), bytes.size());
#endif
    }

    /// Marks `bytes` as usable again for AddressSanitizer; does nothing without it.
    inline void unpoison([[maybe_unused]] std::span<const std::byte> bytes) noexcept
    {
#ifdef NVLIB_MEMORY_ADDRESS_SANITIZER
        __asan_unpoison_memory_region(bytes.data(), bytes.size());
#endif
    }
}
