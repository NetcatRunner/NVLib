/// @file
/// @brief Finding the files of a program and the folders of its user with NVLib::System.

#include <NVLib/System/Paths.hpp>

#include <cstdlib>
#include <filesystem>
#include <print>

namespace System = NVLib::System;

int main()
{
    // The running program, whatever argv[0] is.
    const auto program = System::executablePath();
    if (!program) {
        std::println("{}", program.error().message());
        return EXIT_FAILURE;
    }
    std::println("{}", program->filename().string());   // NVLibSystemPathsExample

    // A resource shipped next to it, whatever the current folder is.
    if (const auto folder = System::executableDirectory()) {
        const std::filesystem::path logo = *folder / "assets" / "logo.png";
        std::println("{}", logo.string());   // e.g. /opt/app/bin/assets/logo.png

        // The data of an installed program: share/, next to bin/.
        const std::filesystem::path data = folder->parent_path() / "share" / "app";
        std::println("{}", data.string());   // e.g. /opt/app/share/app
    }

    // The settings of the user. Create the folder before writing.
    if (const auto config = System::configDirectory()) {
        const std::filesystem::path settings = *config / "app" / "settings.json";
        std::println("{}", settings.string());   // e.g. /home/user/.config/app/settings.json
    }

    // A cache, which may be deleted at any time.
    if (const auto cache = System::cacheDirectory())
        std::println("{}", (*cache / "app" / "thumbnails").string());   // e.g. /home/user/.cache/app/thumbnails

    return EXIT_SUCCESS;
}
