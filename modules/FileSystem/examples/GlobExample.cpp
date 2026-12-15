/// @file
/// @brief Finding files with glob patterns with NVLib::FileSystem: in a folder, at any depth, at a fixed depth.

#include <NVLib/FileSystem/Glob.hpp>
#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

#include <cstdlib>
#include <filesystem>
#include <print>
#include <string_view>

namespace Fs = NVLib::FileSystem;

int main()
{
    // A small game folder, removed at the end.
    const auto folder = Fs::TemporaryDirectory::create({.prefix = "glob-example-"});
    if (!folder)
        return EXIT_FAILURE;
    const std::filesystem::path& game = folder->path();
    std::filesystem::create_directories(game / "assets" / "icons");
    std::filesystem::create_directories(game / "plugins" / "audio");
    for (const std::string_view file : {"assets/logo.png", "assets/icons/home.png", "assets/readme.txt", "plugins/audio/plugin.json"})
        if (!Fs::writeFile(game / file, "content"))
            return EXIT_FAILURE;

    // Every image, at any depth, sorted: `**` crosses folders, `*` never does.
    if (const auto images = Fs::glob(game, "assets/**/*.png"))
        for (const std::filesystem::directory_entry& image : *images)
            std::println("{}", image.path().lexically_relative(game).string());   // assets/icons/home.png
                                                                                   // assets/logo.png

    // One level down, files only: an entry knows its type.
    if (const auto manifests = Fs::glob(game, "plugins/*/plugin.json"))
        for (const std::filesystem::directory_entry& manifest : *manifests)
            if (manifest.is_regular_file())
                std::println("{}", manifest.path().parent_path().filename().string());   // audio

    // A path tested alone, even at compile time.
    static_assert(Fs::matchesGlob("save-03.dat", "save-[0-9][0-9].dat"));
    std::println("{}", Fs::matchesGlob("src/main.cpp", "**/*.hpp"));   // false

    // A failure is an error code, never an exception.
    if (const auto missing = Fs::glob(game / "missing", "*"); !missing)
        std::println("{}", missing.error().message());   // No such file or directory

    return EXIT_SUCCESS;
}
