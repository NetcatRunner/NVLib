/// @file
/// @brief Memory::LinearAllocator: allocations in the caller's buffer, freed all at once or back to a marker.
#pragma once

#include <algorithm>
#include <bit>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>

#if defined(__SANITIZE_ADDRESS__)
#  include <sanitizer/asan_interface.h>
#endif

namespace NVLib::Memory {

    /// A type that an arena can forget: its destructor does nothing.
    template <typename T>
    concept ArenaObject = std::is_trivially_destructible_v<T> && !std::is_reference_v<T>;

    namespace detail {

        /// Marks `bytes` as freed for AddressSanitizer; does nothing without it.
        inline void poison([[maybe_unused]] std::span<const std::byte> bytes) noexcept
        {
#if defined(__SANITIZE_ADDRESS__)
            __asan_poison_memory_region(bytes.data(), bytes.size());
#endif
        }

        /// Marks `bytes` as usable again for AddressSanitizer; does nothing without it.
        inline void unpoison([[maybe_unused]] std::span<const std::byte> bytes) noexcept
        {
#if defined(__SANITIZE_ADDRESS__)
            __asan_unpoison_memory_region(bytes.data(), bytes.size());
#endif
        }
    }

    /// Hands out the caller's buffer piece by piece, in constant time, and frees it all at once, without touching the heap:
    /// for an audio callback, an embedded target, the temporary arrays of a hot loop.
    /// ```cpp
    /// std::array<std::byte, 4096> storage;
    /// Memory::LinearAllocator scratch{storage};
    /// if (const auto samples = scratch.createArray<float>(512))
    ///     mix(*samples);
    /// scratch.reset();
    /// ```
    /// A request that does not fit returns `nullptr` or `std::nullopt` and changes nothing. Under AddressSanitizer, the free
    /// part of the buffer is poisoned: reading a freed object stops the program.
    /// @warning The buffer must outlive the allocator, and the allocator must outlive what it hands out.
    /// @warning Not thread-safe: one allocator per thread.
    class LinearAllocator final {
    public:
        /// A position to rewind() to.
        class Marker final {
            friend LinearAllocator;

            explicit Marker(std::size_t offset) noexcept : _offset(offset) {}

            std::size_t _offset;
        };

        /// Allocates from `buffer`, which the caller keeps owning.
        explicit LinearAllocator(std::span<std::byte> buffer) noexcept : _buffer(buffer) { detail::poison(_buffer); }

        LinearAllocator(const LinearAllocator&) = delete;
        LinearAllocator& operator=(const LinearAllocator&) = delete;

        /// Unpoisons the buffer.
        ~LinearAllocator() { detail::unpoison(_buffer); }

        /// @name Allocating
        /// create() and createArray() accept only an ArenaObject: nothing calls the destructor of what they create.
        /// @{

        /// `size` bytes aligned on `alignment`, a power of two (`assert`), or nullptr if they do not fit. `allocate(0)` returns
        /// a pointer that must not be read, or nullptr if its padding does not fit or the buffer has no address.
        [[nodiscard]] void* allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) noexcept
        {
            assert(std::has_single_bit(alignment) && "LinearAllocator::allocate(): the alignment is not a power of two");
            void* address = _buffer.subspan(_used).data();   // NOLINT(misc-const-correctness): std::align() takes a void*&
            std::size_t space = _buffer.size() - _used;
            if (std::align(alignment, size, address, space) == nullptr)
                return nullptr;
            const std::size_t offset = _buffer.size() - space;   // after the padding
            detail::unpoison(_buffer.subspan(offset, size));
            _used = offset + size;
            return address;
        }

        /// A `T` constructed from `arguments`, or nullptr if it does not fit: `create<Point>(1.0F, 2.0F)`. `create<int>()` is 0.
        template <ArenaObject T, typename... Args>
            requires std::constructible_from<T, Args...>
        [[nodiscard]] T* create(Args&&... arguments) noexcept(std::is_nothrow_constructible_v<T, Args...>)
        {
            void* const address = allocate(sizeof(T), alignof(T));
            if (address == nullptr)
                return nullptr;
            return std::construct_at(static_cast<T*>(address), std::forward<Args>(arguments)...);
        }

        /// `count` value-initialized `T` (numbers are 0), or std::nullopt if they do not fit or their size overflows.
        /// `createArray<T>(0)` is an empty span, even when full.
        template <ArenaObject T>
            requires std::default_initializable<T>
        [[nodiscard]] std::optional<std::span<T>> createArray(std::size_t count) noexcept(std::is_nothrow_default_constructible_v<T>)
        {
            if (count == 0)
                return std::span<T>{};
            constexpr auto kLargestObject = static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max());
            if (count > kLargestObject / sizeof(T))   // larger than any buffer; below it, the product cannot overflow
                return std::nullopt;
            void* const address = allocate(count * sizeof(T), alignof(T));
            if (address == nullptr)
                return std::nullopt;
            T* const first = static_cast<T*>(address);
            std::uninitialized_value_construct_n(first, count);
            return std::span<T>{first, count};
        }

        /// @}

        /// @name Freeing
        /// @{

        /// The current position, for rewind().
        [[nodiscard]] Marker mark() const noexcept { return Marker{_used}; }

        /// Frees what was allocated after `marker`, taken from this allocator. Markers are used like a stack: rewinding to one
        /// that an earlier rewind() or reset() has freed is an `assert`.
        void rewind(Marker marker) noexcept
        {
            assert(marker._offset <= _used && "LinearAllocator::rewind(): the marker was freed by an earlier rewind() or reset()");
            const std::size_t offset = std::min(marker._offset, _used);   // with asserts off, a freed marker frees nothing
            detail::poison(_buffer.subspan(offset, _used - offset));
            _used = offset;
        }

        /// Frees everything.
        void reset() noexcept
        {
            detail::poison(_buffer.first(_used));
            _used = 0;
        }

        /// @}

        /// @name State
        /// @{

        /// The bytes handed out, padding included.
        [[nodiscard]] std::size_t used() const noexcept { return _used; }

        /// The size of the buffer.
        [[nodiscard]] std::size_t capacity() const noexcept { return _buffer.size(); }

        /// Whether `pointer` points into the buffer, free part included.
        [[nodiscard]] bool owns(const void* pointer) const noexcept
        {
            // An address below the buffer wraps around to an offset beyond its size.
            return std::bit_cast<std::uintptr_t>(pointer) - std::bit_cast<std::uintptr_t>(_buffer.data()) < _buffer.size();
        }

        /// @}

    private:
        std::span<std::byte> _buffer;
        std::size_t _used = 0;   // from the start of the buffer
    };
}
