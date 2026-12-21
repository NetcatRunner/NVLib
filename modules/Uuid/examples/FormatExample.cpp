/// @file
/// @brief Uuid formatting: print identifiers with std::println and std::format, in a log or a table.

#include <NVLib/Uuid/Format.hpp>
#include <NVLib/Uuid/Type.hpp>

#include <cstdlib>
#include <format>
#include <print>
#include <string>

namespace Uuid = NVLib::Uuid;

using NVLib::Uuid::Literals::operator""_uuid;

int main()
{
    constexpr Uuid::Uuid kRequest = "919108f7-52d1-4320-9bac-f847db4148a8"_uuid;

    // In the line of a log, without building a string for the identifier.
    constexpr int kStatus = 200;
    std::println("request {}: {}", kRequest, kStatus);   // request 919108f7-52d1-4320-9bac-f847db4148a8: 200

    // Its first 8 characters, enough to follow it in a log.
    std::println("[{:.8}] done", kRequest);   // [919108f7] done

    // In the column of a table: the width and the alignment of a string.
    std::println("|{:>40}|", kRequest);   // |    919108f7-52d1-4320-9bac-f847db4148a8|
    std::println("|{:40}|", kRequest);    // |919108f7-52d1-4320-9bac-f847db4148a8    |

    // Into a string, with the rest of a path.
    const std::string path = std::format("saves/{}.dat", kRequest);
    std::println("{}", path);   // saves/919108f7-52d1-4320-9bac-f847db4148a8.dat

    return EXIT_SUCCESS;
}
