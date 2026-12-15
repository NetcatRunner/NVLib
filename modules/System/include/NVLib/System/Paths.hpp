/// @file
/// @brief The path of the running executable, to find what is shipped next to it.
#pragma once

#include <NVLib/System/Export.hpp>

#include <expected>
#include <filesystem>
#include <system_error>

namespace NVLib::System {

    /// @name The running executable
    /// The file of the program, even when a shared library asks, whatever the current folder and `argv[0]`. Asked to the
    /// system at each call: keep the result. `std::errc::no_such_file_or_directory` when the file was deleted or replaced
    /// since the program started, or when `/proc` is not mounted. Implemented on Linux; elsewhere, gives
    /// `std::errc::function_not_supported`.
    /// @{

    /// The absolute path of the executable, symbolic links resolved: `/opt/app/bin/app` when it is started through the link
    /// `/usr/bin/app`.
    [[nodiscard]] NVLIB_SYSTEM_API std::expected<std::filesystem::path, std::error_code> executablePath();

    /// The folder of executablePath(), where the resources of the program are: `*executableDirectory() / "assets"`.
    [[nodiscard]] NVLIB_SYSTEM_API std::expected<std::filesystem::path, std::error_code> executableDirectory();

    /// @}
}
