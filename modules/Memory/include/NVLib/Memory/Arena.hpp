/// @file
/// @brief Memory::Arena and Memory::ArenaScope: memory freed all at once, in blocks kept from one frame to the next.
#pragma once

#include <NVLib/Memory/ArenaObject.hpp>
#include <NVLib/Memory/detail/Sanitizer.hpp>

#include <algorithm>
#include <bit>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace NVLib::Memory {

    namespace detail {

        /// A block of an Arena: memory from the aligned `::operator new`, poisoned until handed out, given back when it dies.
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

    /// Memory freed all at once, for what dies together: the objects of a frame, of a request, of a parsed file.
    /// ```cpp
    /// using NVLib::Memory::Literals::operator""_MiB;
    /// Memory::Arena frame{4_MiB};
    /// while (running) {
    ///     frame.reset();
    ///     const std::span<DrawCall> draws = frame.createArray<DrawCall>(visible.size());
    ///     render(draws, frame.copy(player.name()));
    /// }
    /// ```
    /// An allocation is an addition and a comparison, inlined, as in LinearAllocator. Only a full block leaves it, for the
    /// next block: one kept by reset(), or a new one, twice the previous up to 1 MiB (a larger first block keeps its size),
    /// or the size of a larger request. Blocks never move, and reset() keeps them: the same work each frame stops allocating
    /// after the first. Under AddressSanitizer, what is freed is poisoned. A system without memory is std::bad_alloc.
    /// @warning What the arena hands out dies at reset(), rewind(), release() or with the arena: never keep it longer.
    /// @warning Not thread-safe: one arena per thread.
    class Arena final {
    public:
        /// The size of the first block by default: 64 KiB.
        static constexpr std::size_t kDefaultBlockSize = std::size_t{64} * 1024;

        /// A position to rewind() to.
        class Marker final {
            friend Arena;

            Marker(std::size_t block, std::size_t offset, std::size_t usedBefore) noexcept : _block(block), _offset(offset), _usedBefore(usedBefore) {}

            std::size_t _block;
            std::size_t _offset;       // in that block
            std::size_t _usedBefore;   // used() of the blocks before it
        };

        /// An arena whose first block holds `blockSize` bytes, 1 at least. It allocates nothing before the first request.
        explicit Arena(std::size_t blockSize = kDefaultBlockSize) noexcept : _blockSize(std::max<std::size_t>(blockSize, 1)), _nextBlockSize(_blockSize) {}

        /// Takes the blocks of `other`, which is left empty and usable.
        Arena(Arena&& other) noexcept
            : _blocks(std::move(other._blocks)), _block(other._block), _used(other._used), _current(other._current),
              _usedBefore(other._usedBefore), _blockSize(other._blockSize), _nextBlockSize(other._nextBlockSize)
        {
            other.release();
        }

        /// Gives its blocks back, then takes those of `other`, which is left empty and usable.
        Arena& operator=(Arena&& other) noexcept
        {
            if (this != &other) {
                _blocks = std::move(other._blocks);
                _block = other._block;
                _used = other._used;
                _current = other._current;
                _usedBefore = other._usedBefore;
                _blockSize = other._blockSize;
                _nextBlockSize = other._nextBlockSize;
                other.release();
            }
            return *this;
        }

        Arena(const Arena&) = delete;
        Arena& operator=(const Arena&) = delete;

        /// Gives the blocks back to the system.
        ~Arena() = default;

        /// @name Allocating
        /// They never return nullptr. create() and createArray() accept only an ArenaObject: nothing calls the destructor of
        /// what they create.
        /// @{

        /// `size` bytes aligned on `alignment`, a power of two (`assert`). `allocate(0)` returns a pointer that must not be read.
        [[nodiscard]] void* allocate(std::size_t size, std::size_t alignment = alignof(std::max_align_t))
        {
            assert(std::has_single_bit(alignment) && "Arena::allocate(): the alignment is not a power of two");
            if (void* const address = allocateInBlock(size, alignment))   // NOLINT(misc-const-correctness): the caller writes in it
                return address;
            return allocateInNextBlock(size, alignment);
        }

        /// A `T` constructed from `arguments`: `create<Point>(1.0F, 2.0F)`. `create<int>()` is 0.
        template <ArenaObject T, typename... Args>
            requires std::constructible_from<T, Args...>
        [[nodiscard]] T& create(Args&&... arguments)
        {
            return *std::construct_at(static_cast<T*>(allocate(sizeof(T), alignof(T))), std::forward<Args>(arguments)...);
        }

        /// `count` value-initialized `T` (numbers are 0); `createArray<T>(0)` is an empty span. A size that overflows is an
        /// `assert`, and std::bad_alloc with asserts off.
        template <ArenaObject T>
            requires std::default_initializable<T>
        [[nodiscard]] std::span<T> createArray(std::size_t count)
        {
            if (count == 0)
                return {};
            const bool fits = count <= kLargestSize / sizeof(T);
            assert(fits && "Arena::createArray(): the size overflows");
            T* const first = static_cast<T*>(allocate(fits ? count * sizeof(T) : kLargestSize, alignof(T)));   // too large: std::bad_alloc
            std::uninitialized_value_construct_n(first, count);
            return {first, count};
        }

        /// A copy of `text` in the arena: `frame.copy(player.name())`. An empty text gives an empty view.
        [[nodiscard]] std::string_view copy(std::string_view text)
        {
            if (text.empty())
                return {};
            char* const characters = static_cast<char*>(allocate(text.size(), 1));
            std::ranges::copy(text, characters);
            return {characters, text.size()};
        }

        /// @}

        /// @name Freeing
        /// The blocks stay, for the next allocations; only release() gives them back.
        /// @{

        /// The current position, for rewind().
        [[nodiscard]] Marker mark() const noexcept { return {_current, _used, _usedBefore}; }

        /// Frees what was allocated after `marker`, taken from this arena. Markers are used like a stack: rewinding to one that an
        /// earlier rewind(), reset() or release() has freed is an `assert`.
        void rewind(Marker marker) noexcept
        {
            const bool freed = marker._block > _current || (marker._block == _current && marker._offset > _used);
            assert(!freed && "Arena::rewind(): the marker was freed by an earlier rewind(), reset() or release()");
            if (freed || _blocks.empty())
                return;   // with asserts off, a freed marker frees nothing
            detail::poison(_blocks[marker._block].bytes().subspan(marker._offset));
            for (std::size_t index = marker._block + 1; index <= _current; ++index)
                detail::poison(_blocks[index].bytes());
            _current = marker._block;
            _block = _blocks[_current].bytes();
            _used = marker._offset;
            _usedBefore = marker._usedBefore;
        }

        /// Frees everything, and starts again at the first block.
        void reset() noexcept { rewind({0, 0, 0}); }

        /// Frees everything and gives the blocks back to the system: after a peak, or a level.
        void release() noexcept
        {
            _blocks = std::vector<detail::Block>{};   // clear() would keep the capacity of the vector
            _block = {};
            _used = 0;
            _current = 0;
            _usedBefore = 0;
            _nextBlockSize = _blockSize;
        }

        /// @}

        /// @name State
        /// @{

        /// The bytes handed out, padding included.
        [[nodiscard]] std::size_t used() const noexcept { return _usedBefore + _used; }

        /// The bytes the system gave, every block included.
        [[nodiscard]] std::size_t reserved() const noexcept
        {
            std::size_t total = 0;
            for (const detail::Block& block : _blocks)
                total += block.bytes().size();
            return total;
        }

        /// @}

    private:
        static constexpr std::size_t kGrowthLimit = std::size_t{1024} * 1024;   // blocks double up to 1 MiB
        static constexpr auto kLargestSize = static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max());   // of any object

        /// `size` bytes aligned on `alignment` in the current block, or nullptr if they do not fit: the fast path.
        void* allocateInBlock(std::size_t size, std::size_t alignment) noexcept
        {
            void* address = _block.subspan(_used).data();   // NOLINT(misc-const-correctness): std::align() takes a void*&
            std::size_t space = _block.size() - _used;
            if (std::align(alignment, size, address, space) == nullptr)
                return nullptr;
            const std::size_t offset = _block.size() - space;   // after the padding
            detail::unpoison(_block.subspan(offset, size));
            _used = offset + size;
            return address;
        }

        /// Allocates in the next block where the request fits: one kept by reset(), or a new one.
        void* allocateInNextBlock(std::size_t size, std::size_t alignment)
        {
            while (_current + 1 < _blocks.size()) {
                enter(_current + 1);
                if (void* const address = allocateInBlock(size, alignment))   // NOLINT(misc-const-correctness): the caller writes in it
                    return address;
            }
            const bool large = size > _nextBlockSize;   // a block of its own size
            _blocks.emplace_back(large ? size : _nextBlockSize, std::max(alignment, alignof(std::max_align_t)));
            if (!large && _nextBlockSize < kGrowthLimit)
                _nextBlockSize = std::min(2 * _nextBlockSize, kGrowthLimit);
            enter(_blocks.size() - 1);
            return allocateInBlock(size, alignment);   // fits: the block is aligned and large enough
        }

        /// Makes the block `index` the current one, empty.
        void enter(std::size_t index) noexcept
        {
            _usedBefore += _used;
            _current = index;
            _block = _blocks[index].bytes();
            _used = 0;
        }

        std::vector<detail::Block> _blocks;   // in the order they were made
        std::span<std::byte> _block;          // the current one
        std::size_t _used = 0;                // in it, padding included
        std::size_t _current = 0;             // its index
        std::size_t _usedBefore = 0;          // used() of the blocks before it
        std::size_t _blockSize;
        std::size_t _nextBlockSize;
    };

    /// Temporary memory: rewinds the arena at the end of the scope, which frees what was allocated in it and keeps the blocks.
    /// ```cpp
    /// const Memory::ArenaScope scratch{arena};
    /// const std::span<int> indices = arena.createArray<int>(count);   // freed at the end of the scope
    /// ```
    /// Scopes nest like the blocks of the language.
    /// @warning What was allocated in the scope dies with it, and the arena must outlive the scope.
    class [[nodiscard]] ArenaScope final {
    public:
        /// Remembers the position of `arena`.
        [[nodiscard]] explicit ArenaScope(Arena& arena) noexcept : _arena(arena), _marker(arena.mark()) {}

        ArenaScope(const ArenaScope&) = delete;
        ArenaScope& operator=(const ArenaScope&) = delete;

        /// Rewinds the arena to that position.
        ~ArenaScope() { _arena.rewind(_marker); }

    private:
        Arena& _arena;
        Arena::Marker _marker;
    };
}
