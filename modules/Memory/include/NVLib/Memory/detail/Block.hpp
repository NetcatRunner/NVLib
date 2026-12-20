/// @file
/// @brief Internal to NVLib::Memory, not part of its API: aligned blocks of memory, for Arena and Pool.
#pragma once

#include <NVLib/Memory/detail/Sanitizer.hpp>

#include <cstddef>
#include <memory>
#include <new>
#include <span>

namespace NVLib::Memory::detail {

    /// Memory from the aligned `::operator new`, poisoned until handed out, given back when it dies.
    class Block final {
    public:
        /// `size` bytes aligned on `alignment`; std::bad_alloc when the system has none left.
        Block(std::size_t size, std::size_t alignment)
            : _bytes(static_cast<std::byte*>(::operator new(size, std::align_val_t{alignment})), Delete{std::align_val_t{alignment}}),
              _size(size)
        {
            poison(bytes());
        }

        /// The bytes of the block.
        [[nodiscard]] std::span<std::byte> bytes() const noexcept { return {_bytes.get(), _size}; }

    private:
        struct Delete final {
            std::align_val_t alignment;
            void operator()(std::byte* bytes) const noexcept { ::operator delete(bytes, alignment); }
        };

        std::unique_ptr<std::byte, Delete> _bytes;
        std::size_t _size;
    };
}
