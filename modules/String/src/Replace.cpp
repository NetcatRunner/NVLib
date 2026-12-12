#include <NVLib/String/Replace.hpp>

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

namespace NVLib::String {

    namespace {

        /// The result of replaceEvery(): `text` stays empty, without any allocation, when `count` is 0.
        struct Replaced {
            std::string text;
            std::size_t count = 0;
        };

        /// `str` with every `from` replaced by `to`, in one pass; `from` must not be empty.
        /// It reads `str`, `from` and `to` while it writes into a new string, so they may overlap.
        Replaced replaceEvery(std::string_view str, std::string_view from, std::string_view to)
        {
            Replaced result;
            std::size_t start = 0;
            for (std::size_t match = str.find(from); match != std::string_view::npos; match = str.find(from, start)) {
                if (result.count == 0)   // the first match: one allocation, enough unless `to` is longer than `from`
                    result.text.reserve(str.size() + (to.size() > from.size() ? to.size() - from.size() : 0));
                result.text.append(str.substr(start, match - start));
                result.text.append(to);
                start = match + from.size();
                ++result.count;
            }
            if (result.count > 0)
                result.text.append(str.substr(start));
            return result;
        }

    }

    std::size_t replaceAll(std::string& str, std::string_view from, std::string_view to)
    {
        if (from.empty())
            return 0;
        Replaced result = replaceEvery(str, from, to);
        if (result.count > 0)
            str = std::move(result.text);
        return result.count;
    }

    std::string replaceAllCopy(std::string_view str, std::string_view from, std::string_view to)
    {
        if (from.empty())
            return std::string(str);
        Replaced result = replaceEvery(str, from, to);
        return result.count > 0 ? std::move(result.text) : std::string(str);
    }

    bool replaceFirst(std::string& str, std::string_view from, std::string_view to)
    {
        const std::size_t match = from.empty() ? std::string::npos : str.find(from);
        if (match == std::string::npos)
            return false;
        str.replace(match, from.size(), to);
        return true;
    }
}
