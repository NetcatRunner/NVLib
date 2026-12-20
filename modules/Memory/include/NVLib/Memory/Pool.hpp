/// @file
/// @brief Memory::Pool: objects of one type, recycled at addresses that never move.
#pragma once

#include <NVLib/Memory/detail/Block.hpp>
#include <NVLib/Memory/detail/Sanitizer.hpp>

#include <algorithm>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <limits>
#include <memory>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace NVLib::Memory {

    /// Objects of one type, created and destroyed in any order: particles, tree nodes, connections, jobs.
    /// ```cpp
    /// Memory::Pool<Connection> connections{256};
    /// const Memory::Pool<Connection>::Pointer client = connections.makeUnique(socket);   // given back when it dies
    /// Connection* const peer = connections.create(socket);
    /// connections.destroy(peer);
    /// ```
    /// create() and destroy() take constant time: a free slot stores the link to the next one, and the last slot freed is
    /// the next one used. Objects never move. The pool grows by chunks, and gives its memory back only when it dies. `T` is
    /// any object type but an array or a `const` or `volatile` one: with a destructor, any alignment, even without copy or
    /// move. Under AddressSanitizer, free slots are poisoned. A system without memory is std::bad_alloc.
    /// @warning Destroy every object before the pool: a pool destroyed with living objects is an `assert`, and with asserts
    /// off their destructors never run. A Pointer must not outlive its pool, which cannot move.
    /// @warning Not thread-safe: one pool per thread.
    template <typename T>
        requires std::is_object_v<T> && std::same_as<T, std::remove_cv_t<T>> && (!std::is_array_v<T>)
    class Pool final {
    public:
        /// Objects per chunk by default: 64.
        static constexpr std::size_t kDefaultChunkSize = 64;

        /// The deleter of Pointer: destroys the object in its pool.
        struct Deleter final {
            Pool* pool = nullptr;   ///< The pool of the object.

            /// `pool->destroy(object)`.
            void operator()(T* object) const noexcept { pool->destroy(object); }
        };

        /// A std::unique_ptr that destroys its object in the pool.
        using Pointer = std::unique_ptr<T, Deleter>;

        /// A pool whose chunks hold `chunkSize` objects, 1 at least. It allocates nothing before the first one.
        explicit Pool(std::size_t chunkSize = kDefaultChunkSize) noexcept : _chunkSize(std::clamp<std::size_t>(chunkSize, 1, kLargestCount)) {}

        Pool(const Pool&) = delete;
        Pool& operator=(const Pool&) = delete;

        /// Gives the chunks back to the system. A living object is an `assert`.
        ~Pool() { assert(_size == 0 && "Pool::~Pool(): objects are still alive"); }

        /// @name Objects
        /// @{

        /// A `T` constructed from `arguments`: `create(socket)`; without arguments, value-initialized (0 for an `int`). Never
        /// nullptr; if the constructor throws, the slot stays free.
        template <typename... Args>
            requires std::constructible_from<T, Args...>
        [[nodiscard]] T* create(Args&&... arguments)
        {
            std::unique_ptr<void, GiveBack> slot{takeSlot(), GiveBack{this}};   // given back if the constructor throws
            // NOLINTNEXTLINE(misc-const-correctness): the caller writes in it
            T* const object = std::construct_at(static_cast<T*>(slot.get()), std::forward<Args>(arguments)...);
            static_cast<void>(slot.release());
            ++_size;
            return object;
        }

        /// Destroys `object` and frees its slot; nullptr does nothing. An object of another pool, or one already destroyed, is
        /// undefined behaviour; AddressSanitizer stops the second.
        void destroy(T* object) noexcept
        {
            if (object == nullptr)
                return;
            std::destroy_at(object);
            pushFree(object);
            --_size;
        }

        /// create(), owned by a Pointer: `makeUnique(socket)`.
        template <typename... Args>
            requires std::constructible_from<T, Args...>
        [[nodiscard]] Pointer makeUnique(Args&&... arguments)
        {
            return Pointer{create(std::forward<Args>(arguments)...), Deleter{this}};
        }

        /// @}

        /// @name Capacity
        /// @{

        /// Makes capacity() at least `count`, with one chunk of the missing slots; does nothing if it already is. A count
        /// whose size overflows is an `assert`, and std::bad_alloc with asserts off.
        void reserve(std::size_t count)
        {
            if (count <= _capacity)
                return;
            const bool fits = count - _capacity <= kLargestCount;
            assert(fits && "Pool::reserve(): the size overflows");
            grow(fits ? count - _capacity : kLargestCount);   // too large: std::bad_alloc
        }

        /// The number of living objects.
        [[nodiscard]] std::size_t size() const noexcept { return _size; }

        /// The number of slots, free or not.
        [[nodiscard]] std::size_t capacity() const noexcept { return _capacity; }

        /// @}

    private:
        /// A free slot: a link of the free list.
        struct FreeSlot final {
            FreeSlot* next;
        };

        /// Frees a slot without destroying anything: the guard of create() while the constructor may throw.
        struct GiveBack final {
            Pool* pool;

            void operator()(void* slot) const noexcept { pool->pushFree(slot); }
        };

        // A slot fits a T or a link, and its size keeps the next slot aligned.
        static constexpr std::size_t kSlotAlignment = std::max(alignof(T), alignof(FreeSlot));
        static constexpr std::size_t kSlotSize = (std::max(sizeof(T), sizeof(FreeSlot)) + kSlotAlignment - 1) / kSlotAlignment * kSlotAlignment;
        static constexpr std::size_t kLargestCount = static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()) / kSlotSize;

        /// Pops a free slot, growing the pool if none is left.
        void* takeSlot()
        {
            if (_free == nullptr)
                grow(_chunkSize);
            detail::unpoison(bytesOf(_free));
            return std::exchange(_free, _free->next);
        }

        /// Pushes `slot` onto the free list, poisoned.
        void pushFree(void* slot) noexcept
        {
            _free = std::construct_at(static_cast<FreeSlot*>(slot), FreeSlot{_free});
            detail::poison(bytesOf(slot));
        }

        /// Adds a chunk of `count` free slots, handed out in address order.
        void grow(std::size_t count)
        {
            const std::span<std::byte> chunk = _chunks.emplace_back(count * kSlotSize, kSlotAlignment).bytes();
            detail::unpoison(chunk);   // for the links: pushFree() poisons each slot
            for (std::size_t index = count; index > 0; --index)
                pushFree(chunk.subspan((index - 1) * kSlotSize, kSlotSize).data());
            _capacity += count;
        }

        /// The bytes of `slot`.
        static std::span<const std::byte> bytesOf(const void* slot) noexcept { return {static_cast<const std::byte*>(slot), kSlotSize}; }

        std::vector<detail::Block> _chunks;
        FreeSlot* _free = nullptr;   // the head of the free list
        std::size_t _size = 0;
        std::size_t _capacity = 0;
        std::size_t _chunkSize;
    };
}
