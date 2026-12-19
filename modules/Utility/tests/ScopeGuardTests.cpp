#include <NVLib/Utility/ScopeGuard.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>
#include <vector>

namespace Utility = NVLib::Utility;

namespace {

    using Order = std::vector<int>;

    /// A guard over a function pointer, for the checks of the type.
    using PointerGuard = Utility::ScopeGuard<void (*)()>;

    int gPointerCalls = 0;   // NOLINT(cppcoreguidelines-avoid-non-const-global-variables): a function pointer captures nothing

    void countPointerCall()
    {
        ++gPointerCalls;
    }

    /// A value that can be moved, but not copied.
    class MoveOnly final {
    public:
        explicit MoveOnly(int value) noexcept : _value(value) {}
        MoveOnly(MoveOnly&&) noexcept = default;
        MoveOnly& operator=(MoveOnly&&) noexcept = default;
        MoveOnly(const MoveOnly&) = delete;
        MoveOnly& operator=(const MoveOnly&) = delete;
        ~MoveOnly() = default;

        [[nodiscard]] int value() const noexcept { return _value; }

    private:
        int _value;
    };

    /// A function object callable only as an rvalue: the guard calls it as an lvalue, so it is refused.
    struct RvalueOnly final {
        void operator()() && {}
    };

    template <typename F>
    concept Guardable = requires { typename Utility::ScopeGuard<F>; };

    /// Leaves early or not: the guard runs either way, after the value returned is computed.
    int step(int& runs, bool leaveEarly)
    {
        const Utility::ScopeGuard guard{[&] { ++runs; }};
        if (leaveEarly)
            return -1;
        return runs;
    }

    /// A function outside NVLib, without any `using`: the macro names everything from `::NVLib`.
    namespace Client {

        int deferred()
        {
            int value = 0;
            {
                NVLIB_DEFER { value = 1; };
            }
            return value;
        }

    }

}

// ── Compile time: called as an lvalue, neither copied nor moved, a function and a bool ──────────

static_assert(!std::is_copy_constructible_v<PointerGuard> && !std::is_move_constructible_v<PointerGuard>);
static_assert(!std::is_copy_assignable_v<PointerGuard> && !std::is_move_assignable_v<PointerGuard>);
static_assert(sizeof(PointerGuard) == 2 * sizeof(void (*)()));
static_assert(std::is_nothrow_destructible_v<PointerGuard>);
static_assert(Guardable<void (*)()> && !Guardable<RvalueOnly> && !Guardable<int>);

// ── ScopeGuard ──────────────────────────────────────────────────────────────────────────────────

TEST(UtilityScopeGuardTests, RunsOnceAtTheEndOfTheScope)
{
    int runs = 0;
    {
        const Utility::ScopeGuard guard{[&] { ++runs; }};
        EXPECT_EQ(runs, 0);
    }
    EXPECT_EQ(runs, 1);
}

TEST(UtilityScopeGuardTests, RunsOnAnEarlyReturn)
{
    int runs = 0;
    EXPECT_EQ(step(runs, true), -1);
    EXPECT_EQ(runs, 1);
    EXPECT_EQ(step(runs, false), 1);   // read before the guard runs
    EXPECT_EQ(runs, 2);
}

TEST(UtilityScopeGuardTests, RunsAtEachTurnOfALoop)
{
    Order order;
    for (int turn = 0; turn < 3; ++turn) {
        const Utility::ScopeGuard guard{[&] { order.push_back(turn); }};
        EXPECT_EQ(order.size(), static_cast<std::size_t>(turn));
    }
    EXPECT_EQ(order, (Order{0, 1, 2}));
}

TEST(UtilityScopeGuardTests, NeverRunsOnceReleased)
{
    int runs = 0;
    {
        Utility::ScopeGuard guard{[&] { ++runs; }};
        guard.release();
        guard.release();
    }
    EXPECT_EQ(runs, 0);
}

TEST(UtilityScopeGuardTests, RunsInTheReverseOrder)
{
    Order order;
    {
        const Utility::ScopeGuard first{[&] { order.push_back(1); }};
        const Utility::ScopeGuard second{[&] { order.push_back(2); }};
        const Utility::ScopeGuard third{[&] { order.push_back(3); }};
    }
    EXPECT_EQ(order, (Order{3, 2, 1}));
}

TEST(UtilityScopeGuardTests, HoldsAMoveOnlyLambdaAndAFunctionPointer)
{
    int seen = 0;
    {
        MoveOnly owned{4};
        const Utility::ScopeGuard guard{[value = std::move(owned), &seen] { seen = value.value(); }};
    }
    EXPECT_EQ(seen, 4);

    gPointerCalls = 0;
    {
        const Utility::ScopeGuard guard{&countPointerCall};
    }
    EXPECT_EQ(gPointerCalls, 1);
}

TEST(UtilityScopeGuardTests, IgnoresTheResultAndAcceptsAMutableLambda)
{
    int runs = 0;
    {
        const Utility::ScopeGuard guard{[&] { return ++runs; }};
        const Utility::ScopeGuard counter{[&, calls = 0]() mutable { runs += ++calls; }};
    }
    EXPECT_EQ(runs, 2);
}

// ── NVLIB_DEFER ─────────────────────────────────────────────────────────────────────────────────

TEST(UtilityScopeGuardTests, DefersSeveralBlocksInTheReverseOrder)
{
    Order order;
    {
        NVLIB_DEFER { order.push_back(1); };
        NVLIB_DEFER { order.push_back(2); };
        {
            NVLIB_DEFER { order.push_back(3); };
        }
        EXPECT_EQ(order, Order{3});
    }
    EXPECT_EQ(order, (Order{3, 2, 1}));
}

TEST(UtilityScopeGuardTests, DefersAtEachTurnOfALoopAndMixesWithAGuard)
{
    Order order;
    for (int turn = 0; turn < 2; ++turn) {
        NVLIB_DEFER { order.push_back(turn); };
        const Utility::ScopeGuard guard{[&] { order.push_back(-1); }};
    }
    EXPECT_EQ(order, (Order{-1, 0, -1, 1}));
}

TEST(UtilityScopeGuardTests, DefersInAFunctionOutsideNVLib)
{
    EXPECT_EQ(Client::deferred(), 1);
}

TEST(UtilityScopeGuardTests, DefersWithTheLastValueOfAVariable)
{
    int value = 1;
    int seen = 0;
    {
        NVLIB_DEFER { seen = value; };
        value = 2;
    }
    EXPECT_EQ(seen, 2);
}

TEST(UtilityScopeGuardTests, LeavesOnlyTheBlockOnAReturnInside)
{
    Order order;
    {
        NVLIB_DEFER {
            order.push_back(1);
            if (!order.empty())
                return;
            order.push_back(2);
        };
    }
    order.push_back(3);
    EXPECT_EQ(order, (Order{1, 3}));
}
