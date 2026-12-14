/// @file
/// @brief Temporary directories and files, removed at the end of their scope, with NVLib::System.

#include <NVLib/System/Temporary.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <print>
#include <system_error>

namespace System = NVLib::System;

int main()
{
    // A scratch directory, removed with its content at the end of the scope.
    std::filesystem::path scratch;
    {
        const auto directory = System::TemporaryDirectory::create("example-");
        if (!directory)
            return EXIT_FAILURE;
        scratch = directory->path();
        std::ofstream(scratch / "notes.txt") << "draft\n";
        std::println("{}", scratch.string());   // e.g. /tmp/example-Xa9fQ2
    }
    std::error_code error;
    std::println("removed: {}", !std::filesystem::exists(scratch, error));   // removed: true

    // An empty file that keeps its extension.
    if (const auto file = System::TemporaryFile::create("report-", ".json"))
        std::println("{}", file->path().filename().string());   // e.g. report-k3Lm9Q.json

    // release() keeps it on disk: removing it is then the caller's job.
    if (auto file = System::TemporaryFile::create()) {
        const std::filesystem::path kept = file->release();
        std::println("kept: {}", std::filesystem::exists(kept, error));   // kept: true
        std::filesystem::remove(kept, error);
    }

    // A failure is an error code, never an exception.
    if (const auto invalid = System::TemporaryDirectory::create("a/b"); !invalid)
        std::println("{}", invalid.error().message());   // Invalid argument

    return EXIT_SUCCESS;
}
