/// @file
/// @brief Joining strings and numbers with NVLib::String.

#include <NVLib/String/Join.hpp>
#include <NVLib/Core/Version.hpp>

#include <cstdlib>
#include <print>
#include <string>
#include <vector>

int main()
{
    namespace Str = NVLib::String;

    std::println("{}", NVLib::buildDescription());   // NVLib 0.5.0 (GCC, Debug)

    const std::vector<std::string> words = {"alpha", "beta", "gamma"};
    std::println("{}", Str::join(words, ", "));        // alpha, beta, gamma
    std::println("{}", Str::join({1, 2, 3}, " + "));   // 1 + 2 + 3
    std::println("{}", Str::joinString(words, '/'));   // alpha/beta/gamma

    return EXIT_SUCCESS;
}
