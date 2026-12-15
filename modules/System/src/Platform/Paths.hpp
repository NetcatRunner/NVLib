/// @file
/// @brief The paths that only the system knows. Private to the module: one implementation per system, in the folder of its
/// name.
#pragma once

#include <expected>
#include <filesystem>
#include <system_error>

namespace NVLib::System::detail {

    /// A path to the file of the running executable, which may be or hold a symbolic link, and may not exist any more.
    [[nodiscard]] std::expected<std::filesystem::path, std::error_code> executableFile();
}
