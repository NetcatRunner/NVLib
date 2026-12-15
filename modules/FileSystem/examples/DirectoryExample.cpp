/// @file
/// @brief Folders with NVLib::FileSystem: created private from the start, measured, and emptied while kept.

#include <NVLib/FileSystem/Directory.hpp>
#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <print>
#include <string>

namespace Fs = NVLib::FileSystem;

int main()
{
    // The example works in a scratch folder, removed at the end.
    const auto folder = Fs::TemporaryDirectory::create({.prefix = "directory-example-"});
    if (!folder)
        return EXIT_FAILURE;

    // A folder for secrets, private from its creation, parents included.
    const std::filesystem::path keys = folder->path() / "app" / "keys";
    if (Fs::createDirectories(keys, std::filesystem::perms::owner_all))
        std::println("private: {}", std::filesystem::status(keys).permissions() == std::filesystem::perms::owner_all);   // private: true

    // The size of a cache, at every depth.
    constexpr std::size_t kIndexSize = 100;
    constexpr std::size_t kThumbnailSize = 924;
    const std::filesystem::path cache = folder->path() / "app" / "cache";
    if (!Fs::createDirectories(cache / "thumbnails") || !Fs::writeFile(cache / "index", std::string(kIndexSize, 'x'))
        || !Fs::writeFile(cache / "thumbnails" / "1.png", std::string(kThumbnailSize, 'x')))
        return EXIT_FAILURE;
    if (const auto size = Fs::directorySize(cache))
        std::println("cache: {} bytes", *size);   // cache: 1024 bytes

    // Empty it, and keep the folder.
    if (const auto removed = Fs::clearDirectory(cache))
        std::println("removed {}, kept: {}", *removed, std::filesystem::is_directory(cache));   // removed 3, kept: true

    // A failure is an error code, never an exception.
    if (const auto missing = Fs::directorySize(folder->path() / "missing"); !missing)
        std::println("{}", missing.error().message());   // No such file or directory

    return EXIT_SUCCESS;
}
