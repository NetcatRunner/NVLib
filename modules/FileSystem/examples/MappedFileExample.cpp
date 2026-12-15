/// @file
/// @brief Reading a file in place, without copying it, with NVLib::FileSystem::MappedFile.

#include <NVLib/FileSystem/MappedFile.hpp>
#include <NVLib/String/Split.hpp>
#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

#include <cstdlib>
#include <filesystem>
#include <print>

namespace Str = NVLib::String;
namespace Fs = NVLib::FileSystem;

int main()
{
    // A small dictionary to map, written in a scratch folder removed at the end.
    const auto folder = Fs::TemporaryDirectory::create({.prefix = "mapped-example-"});
    if (!folder)
        return EXIT_FAILURE;
    const std::filesystem::path words = folder->path() / "words.txt";
    if (!Fs::writeFile(words, "apple\nbanana\ncherry\n"))
        return EXIT_FAILURE;

    // Map it: the bytes are read in place, loaded by the system as they are read.
    const auto mapped = Fs::MappedFile::open(words);
    if (!mapped)
        return EXIT_FAILURE;
    std::println("{} bytes", mapped->size());   // 20 bytes

    // Parse it with views into the mapping: split() copies nothing.
    const auto lines = Str::split(mapped->text(), "\n");
    std::println("{} lines, the last: {}", lines.size(), lines.back());   // 3 lines, the last: cherry

    // A failure is an error code, never an exception.
    if (const auto missing = Fs::MappedFile::open(folder->path() / "missing.txt"); !missing)
        std::println("{}", missing.error().message());   // No such file or directory

    return EXIT_SUCCESS;
}
