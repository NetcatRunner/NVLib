/// @file
/// @brief The types an arena can hold, checked at compile time, with NVLib::Memory::ArenaObject.

#include <NVLib/Memory/ArenaObject.hpp>

#include <cstdlib>
#include <print>
#include <string>
#include <string_view>

namespace Memory = NVLib::Memory;

namespace {

    struct Particle final {
        float x;
        float y;
    };

    /// A name that points into the arena: its destructor does nothing.
    struct Label final {
        std::string_view text;
    };

    /// A name that owns its characters: its destructor frees them.
    struct Name final {
        std::string text;
    };

}

// A type of your own is checked where it is declared.
static_assert(Memory::ArenaObject<Particle>);

int main()
{
    // A view can live in an arena; a type that owns memory cannot, since nothing would call its destructor.
    std::println("{} {}", Memory::ArenaObject<Label>, Memory::ArenaObject<Name>);   // true false

    // Neither can a reference.
    std::println("{}", Memory::ArenaObject<int&>);   // false

    return EXIT_SUCCESS;
}
