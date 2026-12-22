/// @file
/// @brief Identifiers ordered by time with NVLib::Uuid: primary keys, the import of existing rows, the date of an identifier.

#include <NVLib/Uuid/Format.hpp>
#include <NVLib/Uuid/Type.hpp>
#include <NVLib/Uuid/V7.hpp>

#include <chrono>
#include <cstdlib>
#include <map>
#include <print>
#include <string_view>

namespace Uuid = NVLib::Uuid;

using NVLib::Uuid::Literals::operator""_uuid;
using std::chrono_literals::operator""h;
using std::chrono_literals::operator""ms;
using std::chrono_literals::operator""y;

int main()
{
    // The primary keys of a table: each new row goes to the end of the index, even within one millisecond.
    Uuid::V7Generator ids;   // one per thread or per table
    const Uuid::Uuid first = ids.next();
    const Uuid::Uuid second = ids.next();
    std::println("version {}, {}", first.version(), first < second);   // version 7, true

    // Existing rows, with the date of each: sorted by identifier, they are sorted by date.
    constexpr Uuid::Timestamp kMarch = std::chrono::sys_days(2024y / 3 / 1) + 8h;
    constexpr Uuid::Timestamp kDecember = std::chrono::sys_days(2025y / 12 / 9) + 13h;
    std::map<Uuid::Uuid, std::string_view> orders;
    orders.emplace(Uuid::generateV7(kDecember), "a keyboard");
    orders.emplace(Uuid::generateV7(kMarch), "a screen");
    orders.emplace(Uuid::generateV7(kDecember + 1ms), "a mouse");
    for (const auto& [id, order] : orders)
        std::println("{:.13} {}", id, order);   // 018df906-f800 a screen, 019b0332-8080 a keyboard, 019b0332-8081 a mouse

    // When was this row created?
    if (const auto date = Uuid::timestamp("017f22e2-79b0-7cc3-98c4-dc0c0c07398f"_uuid))
        std::println("{:%F %T} UTC", *date);   // 2022-02-22 19:22:22.000 UTC

    // The other versions have no such date.
    std::println("{}", Uuid::timestamp("919108f7-52d1-4320-9bac-f847db4148a8"_uuid).has_value());   // false

    return EXIT_SUCCESS;
}
