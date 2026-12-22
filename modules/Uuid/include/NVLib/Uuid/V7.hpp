/// @file
/// @brief Uuid::generateV7() and Uuid::V7Generator: identifiers ordered by time; Uuid::timestamp(), their date.
#pragma once

#include <NVLib/Uuid/Export.hpp>
#include <NVLib/Uuid/Type.hpp>

#include <chrono>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace NVLib::Uuid {

    /// The date of a version 7 identifier: in UTC, to the millisecond.
    using Timestamp = std::chrono::sys_time<std::chrono::milliseconds>;

    /// @name Version 7
    /// Identifiers that start with their date, by [RFC 9562](https://www.rfc-editor.org/rfc/rfc9562): 48 bits of Unix
    /// milliseconds, the version, the variant and 74 random bits. For primary keys: new rows go to the end of the index, and
    /// sorting by identifier sorts by date.
    /// @warning The identifier tells its date to anyone who sees it: when it must stay private, use generateV4().
    /// @warning Like generateV4(), they throw when the system has no randomness to give.
    /// @{

    /// An identifier of now. Two of the same millisecond are in no particular order: for a strict one, use V7Generator.
    /// Thread-safe.
    [[nodiscard]] NVLIB_UUID_API Uuid generateV7();

    /// An identifier of `time`, such as the date of an existing row. A date before 1970 or beyond 48 bits (the year 10889) is
    /// an `assert`.
    [[nodiscard]] NVLIB_UUID_API Uuid generateV7(Timestamp time);

    /// The date of a version 7 identifier; std::nullopt for another version.
    [[nodiscard]] constexpr std::optional<Timestamp> timestamp(const Uuid& uuid) noexcept
    {
        constexpr unsigned kVersion = 7;
        constexpr std::size_t kTimeBytes = 6;

        if (uuid.version() != kVersion)
            return std::nullopt;
        std::int64_t milliseconds = 0;
        for (const std::byte byte : std::span(uuid.bytes()).first<kTimeBytes>())   // the high byte first
            milliseconds = (milliseconds << CHAR_BIT) | std::to_integer<std::int64_t>(byte);
        return Timestamp(std::chrono::milliseconds(milliseconds));
    }

    /// @}

    /// Version 7 identifiers, each one greater than the one before, even within one millisecond or when the clock goes back:
    /// ```cpp
    /// V7Generator ids;   // one per thread or per table
    /// database.insert(ids.next(), order);
    /// ```
    /// A counter of 12 bits follows the date (RFC 9562 §6.2, method 1): random below 2,048 in each new millisecond, then one
    /// more each time. When it is full, the date moves one millisecond ahead of the clock; when the clock goes back, the last
    /// date stays. Two generators are ordered by millisecond only.
    /// @warning Not thread-safe: use one per thread, or a mutex.
    /// @warning As generateV7(): the identifier tells its date, and next() throws when the system has no randomness to give.
    class NVLIB_UUID_API V7Generator final {
    public:
        V7Generator() noexcept = default;
        ~V7Generator() = default;

        V7Generator(const V7Generator&) = delete;
        V7Generator& operator=(const V7Generator&) = delete;

        /// The next identifier, of now.
        [[nodiscard]] Uuid next();

        /// The next identifier, of `time`: the clock of a test or of a replay. A date before 1970 or beyond 48 bits is an
        /// `assert`.
        [[nodiscard]] Uuid next(Timestamp time);

    private:
        Timestamp _time{std::chrono::milliseconds{-1}};   // of the last identifier; at first, before any date
        std::uint32_t _counter = 0;
    };
}
