/// @file
/// @brief Identifiers with NVLib::Uuid: read from outside, keys of a table, constants of the code.

#include <NVLib/Uuid/Type.hpp>

#include <cstdlib>
#include <print>
#include <string_view>
#include <unordered_map>

namespace Uuid = NVLib::Uuid;

using NVLib::Uuid::Literals::operator""_uuid;

namespace {

    constexpr Uuid::Uuid kTextureType = "f81d4fae-7dec-11d0-a765-00a0c91e6bf6"_uuid;
    constexpr Uuid::Uuid kSoundType = "919108f7-52d1-4320-9bac-f847db4148a8"_uuid;

    /// The name of the type written in the header of an asset.
    std::string_view typeName(std::string_view text)
    {
        static const std::unordered_map<Uuid::Uuid, std::string_view> kNames = {{kTextureType, "texture"}, {kSoundType, "sound"}};

        const auto id = Uuid::parse(text);
        if (!id)
            return "not an identifier";
        const auto name = kNames.find(*id);
        return name != kNames.end() ? name->second : "unknown type";
    }

}

int main()
{
    // Input from outside: either case is the same identifier, anything but the canonical form is refused.
    std::println("{}", typeName("f81d4fae-7dec-11d0-a765-00a0c91e6bf6"));     // texture
    std::println("{}", typeName("919108F7-52D1-4320-9BAC-F847DB4148A8"));     // sound
    std::println("{}", typeName("00000000-0000-0000-0000-000000000001"));     // unknown type
    std::println("{}", typeName("{f81d4fae-7dec-11d0-a765-00a0c91e6bf6}"));   // not an identifier

    // Its text, for a file or a request.
    std::println("{}", Uuid::toString(kSoundType));   // 919108f7-52d1-4320-9bac-f847db4148a8

    // Its 16 bytes, for a packet or a binary column of a database, and back.
    const Uuid::Uuid copy(kSoundType.bytes());
    std::println("{} bytes, {}", copy.bytes().size(), copy == kSoundType);   // 16 bytes, true

    // The nil identifier, the default one: no asset.
    constexpr Uuid::Uuid kNone;
    std::println("{} {}", kNone.isNil(), Uuid::toString(kNone));   // true 00000000-0000-0000-0000-000000000000

    // Version 7 starts with the date: the order of the identifiers is the one of their creation.
    constexpr Uuid::Uuid kOlder = "017f22e2-79b0-7cc3-98c4-dc0c0c07398f"_uuid;
    constexpr Uuid::Uuid kNewer = "017f22e2-79b1-7000-8000-000000000000"_uuid;
    std::println("version {}, {}", kOlder.version(), kOlder < kNewer);   // version 7, true

    return EXIT_SUCCESS;
}
