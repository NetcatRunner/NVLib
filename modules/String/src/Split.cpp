#include <NVLib/String/Split.hpp>

#include <cstddef>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace NVLib::String {

    std::vector<std::string_view> split(std::string_view str, std::string_view delimiters)
    {
        std::vector<std::string_view> parts;

        std::size_t start = str.find_first_not_of(delimiters);
        while (start != std::string_view::npos) {
            const std::size_t end = str.find_first_of(delimiters, start);
            parts.push_back(str.substr(start, end - start));
            start = str.find_first_not_of(delimiters, end);
        }
        return parts;
    }

    std::vector<std::string> splitString(std::string_view str, std::string_view delimiters)
    {
        return split(str, delimiters) | std::ranges::to<std::vector<std::string>>();
    }

    std::vector<std::string> splitQuoted(std::string_view str, std::string_view delimiters, char quote)
    {
        std::vector<std::string> parts;
        std::string part;
        bool inQuotes = false;
        bool inPart = false;   // a part has started: tells an empty quoted part "" from no part at all

        for (const char c : str) {
            if (c == quote) {
                inQuotes = !inQuotes;
                inPart = true;
            } else if (!inQuotes && delimiters.contains(c)) {
                if (inPart) {
                    parts.push_back(std::exchange(part, {}));
                    inPart = false;
                }
            } else {
                part += c;
                inPart = true;
            }
        }
        if (inPart)
            parts.push_back(std::move(part));
        return parts;
    }
}
