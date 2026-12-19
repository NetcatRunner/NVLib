/// @file
/// @brief Combining options in a typed set, and talking to a C API, with NVLib::Utility.

#include <NVLib/Utility/Flags.hpp>

#include <cstdint>
#include <cstdlib>
#include <print>
#include <string_view>

namespace Utility = NVLib::Utility;

namespace {

    /// The options of a picture export: each value is a mask of one bit.
    enum class Export : std::uint8_t { Metadata = 1, Compressed = 2, Thumbnail = 4 };
    NVLIB_ENABLE_FLAGS(Export)

    /// Clearer at the call site than three `bool` parameters.
    void exportTo(std::string_view path, Utility::Flags<Export> options)
    {
        std::println("{}: metadata {}, compressed {}, thumbnail {}", path, options.has(Export::Metadata), options.has(Export::Compressed),
                     options.has(Export::Thumbnail));
    }

    /// Stands for a C API: it takes and returns an integer.
    std::uint8_t supportedOptions(std::uint8_t wanted)
    {
        constexpr std::uint8_t kSupported = 0b011;
        return wanted & kSupported;
    }

}

int main()
{
    // Several options, one, or none.
    exportTo("photo.png", Export::Metadata | Export::Compressed);   // photo.png: metadata true, compressed true, thumbnail false
    exportTo("small.png", Export::Thumbnail);                       // small.png: metadata false, compressed false, thumbnail true
    exportTo("raw.png", {});                                        // raw.png: metadata false, compressed false, thumbnail false

    // Changing a set.
    Utility::Flags<Export> options = Export::Metadata;
    options.set(Export::Compressed | Export::Thumbnail).clear(Export::Metadata);
    std::println("{}", options == (Export::Compressed | Export::Thumbnail));   // true
    std::println("{}", options.hasAny(Export::Metadata | Export::Thumbnail));   // true

    // To a C API and back, through the integer.
    const auto supported = Utility::Flags<Export>::fromRaw(supportedOptions(options.raw()));
    if (const auto refused = options & ~supported)
        std::println("refused: {:#05b}", refused.raw());   // refused: 0b100

    return EXIT_SUCCESS;
}
