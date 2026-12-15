/// @file
/// @brief Finding what is shipped next to a program, wherever it is started from, with NVLib::System.

#include <NVLib/System/Paths.hpp>

#include <cstdlib>
#include <filesystem>
#include <print>

namespace System = NVLib::System;

int main()
{
    // The running program: not argv[0], which may be relative, a link, or anything else.
    const auto program = System::executablePath();
    if (!program) {
        std::println("{}", program.error().message());
        return EXIT_FAILURE;
    }
    std::println("{}", program->filename().string());   // NVLibSystemPathsExample

    // A resource next to it: not in the current folder, which depends on where the program is started from.
    if (const auto folder = System::executableDirectory()) {
        const std::filesystem::path logo = *folder / "assets" / "logo.png";
        std::println("{}", logo.string());   // e.g. /opt/app/bin/assets/logo.png

        // The usual folders of an installed program: bin/ for it, share/ for its data.
        const std::filesystem::path data = folder->parent_path() / "share" / "app";
        std::println("{}", data.string());   // e.g. /opt/app/share/app
    }

    return EXIT_SUCCESS;
}
