/// @file
/// @brief Temporary directories and files, removed at the end of their scope or persisted, with NVLib::FileSystem.

#include <NVLib/FileSystem/Temporary.hpp>
#include <NVLib/FileSystem/File.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <print>
#include <system_error>

namespace Fs = NVLib::FileSystem;

int main()
{
    // A scratch directory, removed with its content at the end of the scope.
    std::filesystem::path scratch;
    {
        const auto directory = Fs::TemporaryDirectory::create({.prefix = "example-"});
        if (!directory)
            return EXIT_FAILURE;
        scratch = directory->path();
        std::ofstream(scratch / "notes.txt") << "draft\n";
        std::println("{}", scratch.string());   // e.g. /tmp/example-Xa9fQ2
    }
    std::error_code error;
    std::println("removed: {}", !std::filesystem::exists(scratch, error));   // removed: true

    // An empty file that keeps its extension.
    if (const auto file = Fs::TemporaryFile::create({.prefix = "report-", .suffix = ".json"}))
        std::println("{}", file->path().filename().string());   // e.g. report-k3Lm9Q.json

    // release() keeps it on disk: removing it is then the caller's job.
    if (auto file = Fs::TemporaryFile::create()) {
        const std::filesystem::path kept = file->release();
        std::println("kept: {}", std::filesystem::exists(kept, error));   // kept: true
        std::filesystem::remove(kept, error);
    }

    // A file written by any means (here a stream), then persisted: renamed atomically over its destination, so that a
    // reader never sees it half written. Created in the folder of its destination, since a rename stays in one file system.
    const auto output = Fs::TemporaryDirectory::create({.prefix = "output-"});
    if (!output)
        return EXIT_FAILURE;
    const std::filesystem::path report = output->path() / "report.csv";
    if (auto file = Fs::TemporaryFile::create({.folder = output->path(), .suffix = ".csv"})) {
        std::ofstream(file->path()) << "name,score\nada,42\n";
        if (file->persist(report))
            std::print("{}", Fs::readFile(report).value_or(""));   // name,score
                                                                    // ada,42
    }

    // A failure is an error code, never an exception.
    if (const auto invalid = Fs::TemporaryDirectory::create({.prefix = "a/b"}); !invalid)
        std::println("{}", invalid.error().message());   // Invalid argument

    return EXIT_SUCCESS;
}
