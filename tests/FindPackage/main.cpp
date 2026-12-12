/// @file
/// @brief A client of NVLib::String, which also gets NVLib::Hash and NVLib::Core: the installed package, found with
/// find_package().

#include <NVLib/Core/Version.hpp>
#include <NVLib/Hash/Fnv1a.hpp>
#include <NVLib/String/Split.hpp>

#include <cstdlib>
#include <print>
#include <string_view>
#include <vector>

int main()
{
    const std::vector<std::string_view> words = NVLib::String::split("modules,of,NVLib", ",");
    std::println("{}: {} words, fnv1a(\"{}\") = {:#018x}", NVLib::buildDescription(), words.size(), words.back(), NVLib::Hash::fnv1a(words.back()));
    return words.size() == 3 ? EXIT_SUCCESS : EXIT_FAILURE;
}
