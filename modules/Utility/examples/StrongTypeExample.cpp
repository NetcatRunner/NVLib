/// @file
/// @brief Identifiers that cannot be swapped, as keys and as arguments, with NVLib::Utility.

#include <NVLib/Utility/StrongType.hpp>

#include <cstdint>
#include <cstdlib>
#include <map>
#include <print>
#include <string>
#include <unordered_map>

namespace Utility = NVLib::Utility;

namespace {

    using UserId = Utility::StrongType<std::uint64_t, struct UserTag>;
    using OrderId = Utility::StrongType<std::uint64_t, struct OrderTag>;
    using UserName = Utility::StrongType<std::string, struct UserNameTag>;

    /// Two identifiers of the same integer type: `cancel(OrderId{7}, UserId{42})` does not compile.
    void cancel(UserId user, OrderId order)
    {
        std::println("user {} cancels order {}", user.raw(), order.raw());
    }

}

int main()
{
    constexpr UserId kAlice{42};
    constexpr UserId kBob{7};
    constexpr OrderId kBook{1001};
    constexpr OrderId kLamp{1002};

    // The arguments are checked by the compiler; the integer is read back with raw().
    cancel(kAlice, kBook);   // user 42 cancels order 1001

    // A key of a table, ordered or not.
    const std::unordered_map<UserId, UserName> names = {{kAlice, UserName{"alice"}}, {kBob, UserName{"bob"}}};
    const std::map<OrderId, UserId> owners = {{kLamp, kBob}, {kBook, kAlice}};
    for (const auto& [order, owner] : owners)
        std::println("order {}: {}", order.raw(), names.find(owner)->second.raw());   // order 1001: alice, then order 1002: bob

    // Compared and ordered like the integer, but only with its own type.
    std::println("{} {}", kBook < kLamp, kAlice != kBob);   // true true

    return EXIT_SUCCESS;
}
