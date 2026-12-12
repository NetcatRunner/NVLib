#include <NVLib/String/Case.hpp>
#include <NVLib/String/Char.hpp>

#include <string>
#include <string_view>

namespace NVLib::String {

    void toLower(std::string& str) noexcept
    {
        for (char& c : str)
            c = toLower(c);
    }

    void toUpper(std::string& str) noexcept
    {
        for (char& c : str)
            c = toUpper(c);
    }

    std::string toLowerCopy(std::string_view str)
    {
        std::string result(str);
        toLower(result);
        return result;
    }

    std::string toUpperCopy(std::string_view str)
    {
        std::string result(str);
        toUpper(result);
        return result;
    }
}
