#include <NVLib/Uuid/V7.hpp>

#include <NVLib/Uuid/Type.hpp>
#include <NVLib/Uuid/V4.hpp>

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <climits>
#include <cstddef>
#include <cstdint>

namespace NVLib::Uuid {

    namespace {

        using Bytes = std::array<std::byte, Uuid::kSize>;

        /// The layout of RFC 9562 §5.7: the date, the version and the high bits of the counter in one byte, its low bits.
        constexpr std::size_t kTimeBytes = 6;
        constexpr std::size_t kVersionByte = 6;
        constexpr std::size_t kCounterByte = 7;
        constexpr std::byte kVersionMask{0xF0};
        constexpr std::byte kVersion{0x70};

        constexpr std::uint64_t kLastTime = (std::uint64_t{1} << (CHAR_BIT * kTimeBytes)) - 1;
        constexpr std::uint32_t kLastCounter = 0x0FFF;
        constexpr std::uint32_t kStartMask = 0x07FF;   // a new counter is below 2,048: at least as many are left

        /// The current date, to the millisecond.
        Timestamp now()
        {
            return std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
        }

        /// `time`, which must fit in 48 bits; without assert(), its low 48 bits.
        Timestamp checked(Timestamp time)
        {
            const auto milliseconds = static_cast<std::uint64_t>(time.time_since_epoch().count());   // before 1970: beyond 48 bits too
            assert(milliseconds <= kLastTime && "Uuid: the date of a version 7 identifier is before 1970 or beyond 48 bits");
            return Timestamp(std::chrono::milliseconds(milliseconds & kLastTime));
        }

        /// The identifier of `time` whose other bits are those of `bytes`, from generateV4().
        Uuid withTime(Bytes bytes, Timestamp time)
        {
            const auto milliseconds = static_cast<std::uint64_t>(time.time_since_epoch().count());
            for (std::size_t index = 0; index < kTimeBytes; ++index)   // the high byte first
                bytes[index] = static_cast<std::byte>(milliseconds >> (CHAR_BIT * (kTimeBytes - 1 - index)));
            bytes[kVersionByte] = (bytes[kVersionByte] & ~kVersionMask) | kVersion;
            return Uuid(bytes);
        }

    }

    Uuid generateV7()
    {
        return generateV7(now());
    }

    Uuid generateV7(Timestamp time)
    {
        return withTime(generateV4().bytes(), checked(time));
    }

    Uuid V7Generator::next()
    {
        return next(now());
    }

    Uuid V7Generator::next(Timestamp time)
    {
        time = checked(time);
        Bytes bytes = generateV4().bytes();   // it can throw: before any change

        if (time > _time || _counter == kLastCounter) {
            const auto random = (std::to_integer<std::uint32_t>(bytes[kVersionByte]) << CHAR_BIT) | std::to_integer<std::uint32_t>(bytes[kCounterByte]);
            _time = std::max(time, checked(_time + std::chrono::milliseconds(1)));
            _counter = random & kStartMask;
        }
        else {
            ++_counter;
        }

        bytes[kVersionByte] = static_cast<std::byte>(_counter >> CHAR_BIT);
        bytes[kCounterByte] = static_cast<std::byte>(_counter);
        return withTime(bytes, _time);
    }

}
