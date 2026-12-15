/// @file
/// @brief Reading and writing whole files with NVLib::FileSystem: text, bytes, appends, new files, secrets and atomic saves.

#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <print>

namespace Fs = NVLib::FileSystem;

int main()
{
    // The example works in a scratch folder, removed at the end.
    const auto folder = Fs::TemporaryDirectory::create({.prefix = "file-example-"});
    if (!folder)
        return EXIT_FAILURE;

    // Write, append, then read the whole file back.
    const std::filesystem::path notes = folder->path() / "notes.txt";
    if (Fs::writeFile(notes, "first") && Fs::appendFile(notes, ", second"))
        std::println("{}", Fs::readFile(notes).value_or(""));   // first, second

    // Save settings atomically: after a crash, the old file or the new one, never half of it.
    const std::filesystem::path settings = folder->path() / "settings.json";
    if (Fs::writeFileAtomic(settings, R"({"volume": 80})"))
        std::println("{}", Fs::readFile(settings).value_or(""));   // {"volume": 80}

    // A secret, private from its creation, and created once: createFile() never replaces a file.
    using enum std::filesystem::perms;
    const std::filesystem::path token = folder->path() / "token";
    if (Fs::createFile(token, "s3cr3t", owner_read | owner_write))
        if (const auto again = Fs::createFile(token, "other"); !again)
            std::println("{}", again.error().message());   // File exists

    // Bytes as they are.
    const std::filesystem::path data = folder->path() / "data.bin";
    const std::array content = {std::byte{0xCA}, std::byte{0xFE}, std::byte{0x00}};
    if (Fs::writeFile(data, content))
        if (const auto bytes = Fs::readFileBytes(data))
            std::println("{} bytes", bytes->size());   // 3 bytes

    // A file whose size the system does not know, and a limit for a path that is not trusted.
    constexpr std::size_t kLimit = 1024;
    std::print("{}", Fs::readFile("/proc/sys/kernel/ostype").value_or("unknown\n"));   // e.g. Linux
    if (const auto endless = Fs::readFile("/dev/zero", kLimit); !endless)
        std::println("{}", endless.error().message());   // File too large

    // A failure is an error code, never an exception.
    if (const auto missing = Fs::readFile(folder->path() / "missing.txt"); !missing)
        std::println("{}", missing.error().message());   // No such file or directory

    return EXIT_SUCCESS;
}
