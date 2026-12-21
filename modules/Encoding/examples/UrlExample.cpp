/// @file
/// @brief Text in URLs with NVLib::Encoding: a search, a path segment, and the query that a server receives.

#include <NVLib/Encoding/Url.hpp>

#include <cstdlib>
#include <print>
#include <vector>

namespace Encoding = NVLib::Encoding;

int main()
{
    // A search typed by a user: its '&' does not start another parameter.
    const std::vector<Encoding::QueryParameter> search = {{.name = "q", .value = "rock & roll"}, {.name = "page", .value = "2"}};
    std::println("/search?{}", Encoding::buildQuery(search));   // /search?q=rock+%26+roll&page=2

    // A file name in a path: one segment, whose '/' is encoded too.
    std::println("/files/{}", Encoding::encodeUrl("AC/DC live.mp3"));   // /files/AC%2FDC%20live.mp3

    // On the server: the query is split, then each part is decoded.
    if (const auto parameters = Encoding::parseQuery("q=caf%C3%A9+noir&debug")) {
        for (const auto& [name, value] : *parameters)
            std::println("{}: '{}'", name, value);   // q: 'café noir', then debug: ''
    }

    // Input from outside: a '%' without two digits is refused.
    std::println("{}", Encoding::decodeUrl("100%").has_value());   // false

    // A decoded text can hold anything: check it before using it as a path.
    if (const auto file = Encoding::decodeUrl("..%2Fpasswords.txt"))
        std::println("{}", *file);   // ../passwords.txt

    return EXIT_SUCCESS;
}
