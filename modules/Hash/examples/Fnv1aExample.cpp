/// @file
/// @brief Hashing strings, and switching on them, with NVLib::Hash.

#include <NVLib/Hash/Fnv1a.hpp>

#include <cstdint>
#include <cstdlib>
#include <print>
#include <string_view>

using NVLib::Hash::Literals::operator""_hash;

namespace {

    /// A command line interpreter: switch on a string, with the hashes computed at compile time.
    void run(std::string_view command)
    {
        switch (NVLib::Hash::fnv1a(command)) {
            case "start"_hash: std::println("{}: starting", command); break;
            case "stop"_hash: std::println("{}: stopping", command); break;
            case "status"_hash: std::println("{}: running", command); break;
            default: std::println("{}: unknown command", command); break;
        }
    }

}

int main()
{
    for (const std::string_view command : {"start", "status", "jump", "stop"})
        run(command);   // start: starting, status: running, jump: unknown command, stop: stopping

    // The same value at compile time and at run time, on every platform.
    constexpr std::uint64_t kId = NVLib::Hash::fnv1a("NVLib");
    std::println("{:#018x}", kId);   // 0x16ae270d573d6a0c

    return EXIT_SUCCESS;
}
