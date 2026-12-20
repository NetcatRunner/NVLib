/// @file
/// @brief Memory::ArenaResource and Memory::LinearResource: the std::pmr containers in an arena or a linear allocator.
#pragma once

#include <NVLib/Memory/Arena.hpp>
#include <NVLib/Memory/LinearAllocator.hpp>
#include <NVLib/Memory/detail/Sanitizer.hpp>

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <memory_resource>

namespace NVLib::Memory {

    /// The memory resource of an Arena, for the std::pmr containers and what they hold.
    /// ```cpp
    /// Memory::ArenaResource resource{frame};
    /// std::pmr::vector<Enemy*> nearby{&resource};
    /// nearby.reserve(64);
    /// ```
    /// deallocate() gives nothing back: the memory returns with the arena. A resource is equal only to itself, so a
    /// container moved to another arena copies its elements. Each allocation is a virtual call: code without containers
    /// calls the arena directly. Under AddressSanitizer, deallocated memory is poisoned.
    /// @warning A container that grows leaves its old arrays in the arena: reserve() first.
    /// @warning The containers die, or are emptied, before the arena frees their memory; the arena outlives the resource.
    class ArenaResource final : public std::pmr::memory_resource {
    public:
        /// Allocates in `arena`.
        explicit ArenaResource(Arena& arena) noexcept : _arena(arena) {}

        ArenaResource(const ArenaResource&) = delete;
        ArenaResource& operator=(const ArenaResource&) = delete;

        /// Frees nothing: the memory stays in the arena.
        ~ArenaResource() override = default;

    private:
        void* do_allocate(std::size_t bytes, std::size_t alignment) override { return _arena.allocate(bytes, alignment); }

        void do_deallocate(void* pointer, std::size_t bytes, std::size_t /*alignment*/) noexcept override
        {
            detail::poison({static_cast<const std::byte*>(pointer), bytes});
        }

        [[nodiscard]] bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }

        Arena& _arena;
    };

    /// The memory resource of a LinearAllocator, for the std::pmr containers and what they hold; `upstream` when it is full.
    /// ```cpp
    /// Memory::LinearAllocator scratch{storage};
    /// Memory::LinearResource resource{scratch, std::pmr::new_delete_resource()};   // the heap when full
    /// std::pmr::vector<float> samples{&resource};
    /// ```
    /// deallocate() gives nothing back to the buffer, and gives back to `upstream` what came from it. The default upstream,
    /// std::pmr::null_memory_resource(), throws std::bad_alloc. A resource is equal only to itself. Under AddressSanitizer,
    /// memory deallocated in the buffer is poisoned.
    /// @warning A container that grows leaves its old arrays in the buffer: reserve() first.
    /// @warning The containers die, or are emptied, before the allocator frees their memory; the allocator and `upstream`
    /// outlive the resource.
    class LinearResource final : public std::pmr::memory_resource {
    public:
        /// Allocates in `allocator`, then from `upstream`, which is not nullptr (`assert`).
        explicit LinearResource(LinearAllocator& allocator, std::pmr::memory_resource* upstream = std::pmr::null_memory_resource()) noexcept
            : _allocator(allocator), _upstream(upstream)
        {
            assert(upstream != nullptr && "LinearResource: the upstream resource is nullptr");
        }

        LinearResource(const LinearResource&) = delete;
        LinearResource& operator=(const LinearResource&) = delete;

        /// Frees nothing: the memory stays in the buffer or with `upstream`.
        ~LinearResource() override = default;

    private:
        void* do_allocate(std::size_t bytes, std::size_t alignment) override
        {
            // One byte at least: a pointer inside the buffer, never its end, so that owns() tells where it came from.
            // NOLINTNEXTLINE(misc-const-correctness): the caller writes in it
            if (void* const pointer = _allocator.allocate(std::max<std::size_t>(bytes, 1), alignment))
                return pointer;
            return _upstream->allocate(bytes, alignment);
        }

        void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override
        {
            if (_allocator.owns(pointer))
                detail::poison({static_cast<const std::byte*>(pointer), bytes});
            else
                _upstream->deallocate(pointer, bytes, alignment);
        }

        [[nodiscard]] bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }

        LinearAllocator& _allocator;
        std::pmr::memory_resource* _upstream;
    };
}
