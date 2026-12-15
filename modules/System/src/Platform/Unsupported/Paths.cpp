#include "Platform/Paths.hpp"

#include <expected>
#include <filesystem>
#include <system_error>

namespace NVLib::System::detail {

    std::expected<std::filesystem::path, std::error_code> executableFile()
    {
        return std::unexpected(std::make_error_code(std::errc::function_not_supported));
    }
}
