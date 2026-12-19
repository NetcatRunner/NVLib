/// @file
/// @brief Utility::ScopeGuard and NVLIB_DEFER: code run at the end of the scope, whatever the `return` taken.
#pragma once

#include <concepts>
#include <functional>
#include <type_traits>
#include <utility>

namespace NVLib::Utility {

    /// Runs `cleanup` once at the end of the scope, unless release() was called: the undo of a change made in several steps.
    /// ```cpp
    /// Utility::ScopeGuard removeRow{[&] { table.remove(row); }};
    /// if (!index.insert(row))
    ///     return false;      // the row is removed
    /// removeRow.release();   // kept
    /// return true;
    /// ```
    /// Several guards run in the reverse order of their declaration. A guard is neither copied nor moved: it belongs to its
    /// scope. It holds the function and one `bool`, without allocation. The result of the function is ignored.
    /// @warning The function runs in a destructor: an exception that leaves it ends the program.
    /// @warning What the function captures by reference must still exist at the end of the scope: declare the guard after it.
    template <typename F>
        requires std::invocable<F&>
    class [[nodiscard]] ScopeGuard final {
    public:
        /// Holds `cleanup`, moved in.
        [[nodiscard]] explicit ScopeGuard(F cleanup) noexcept(std::is_nothrow_move_constructible_v<F>) : _cleanup(std::move(cleanup)) {}

        ScopeGuard(const ScopeGuard&) = delete;
        ScopeGuard& operator=(const ScopeGuard&) = delete;

        /// Runs the function, unless release() was called.
        ~ScopeGuard()
        {
            if (_active)
                static_cast<void>(std::invoke(_cleanup));
        }

        /// The function will not run. Calling it again changes nothing.
        void release() noexcept { _active = false; }

    private:
        F _cleanup;
        bool _active = true;
    };

    namespace detail {

        /// The left side of `NVLIB_DEFER`: `DeferTag{} + [&] { … }` makes a ScopeGuard of the block.
        struct DeferTag final {};

        template <typename F>
            requires std::invocable<F&>
        [[nodiscard]] ScopeGuard<F> operator+(DeferTag /*tag*/, F cleanup) noexcept(std::is_nothrow_move_constructible_v<F>)
        {
            return ScopeGuard<F>(std::move(cleanup));
        }
    }
}

// NOLINTBEGIN(bugprone-macro-parentheses): the macros paste names and declare a variable, they are not expressions

#define NVLIB_DETAIL_CONCAT_IMPL(left, right) left##right
#define NVLIB_DETAIL_CONCAT(left, right) NVLIB_DETAIL_CONCAT_IMPL(left, right)

/// Runs the block that follows at the end of the scope, always: a ScopeGuard without a name, that captures by reference.
/// `NVLIB_DEFER { SDL_DestroyWindow(window); };` The block is the body of a lambda: the semicolon after it is required, and a
/// `return` inside leaves the block only. A cleanup that can be cancelled needs a name: a ScopeGuard. Two on the same line do
/// not compile.
#define NVLIB_DEFER const auto NVLIB_DETAIL_CONCAT(nvlibDefer, __LINE__) = ::NVLib::Utility::detail::DeferTag{} + [&]

// NOLINTEND(bugprone-macro-parentheses)
