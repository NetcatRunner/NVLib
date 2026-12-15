#include "Platform/Paths.hpp"

#include <expected>
#include <filesystem>
#include <system_error>

namespace NVLib::System::detail {

    std::expected<std::filesystem::path, std::error_code> executableFile()
    {
        return "/proc/self/exe";   // a link that the kernel keeps to the file of the process, even renamed
    }
}
