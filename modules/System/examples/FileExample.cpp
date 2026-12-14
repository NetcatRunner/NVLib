/// @file
/// @brief Reading and writing whole files with NVLib::System: text, bytes, appends, new files, secrets and atomic saves.

#include <NVLib/System/File.hpp>
#include <NVLib/System/Temporary.hpp>

#include <array>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <print>

namespace System = NVLib::System;

int main()
{
    // The example works in a scratch folder, removed at the end.
    const auto folder = System::TemporaryDirectory::create("file-example-");
    if (!folder)
        return EXIT_FAILURE;

    // Write, append, then read the whole file back.
    const std::filesystem::path notes = folder->path() / "notes.txt";
    if (System::writeFile(notes, "first") && System::appendFile(notes, ", second"))
        std::println("{}", System::readFile(notes).value_or(""));   // first, second

    // Save settings atomically: after a crash, the old file or the new one, never half of it.
    const std::filesystem::path settings = folder->path() / "settings.json";
    if (System::writeFileAtomic(settings, R"({"volume": 80})"))
        std::println("{}", System::readFile(settings).value_or(""));   // {"volume": 80}

    // A secret, private from its creation, and created once: createFile() never replaces a file.
    using enum std::filesystem::perms;
    const std::filesystem::path token = folder->path() / "token";
    if (System::createFile(token, "s3cr3t", owner_read | owner_write))
        if (const auto again = System::createFile(token, "other"); !again)
            std::println("{}", again.error().message());   // File exists

    // Bytes as they are.
    const std::filesystem::path data = folder->path() / "data.bin";
    const std::array content = {std::byte{0xCA}, std::byte{0xFE}, std::byte{0x00}};
    if (System::writeFile(data, content))
        if (const auto bytes = System::readFileBytes(data))
            std::println("{} bytes", bytes->size());   // 3 bytes

    // A file whose size the system does not know, and a limit for a path that is not trusted.
    constexpr std::size_t kLimit = 1024;
    std::print("{}", System::readFile("/proc/sys/kernel/ostype").value_or("unknown\n"));   // e.g. Linux
    if (const auto endless = System::readFile("/dev/zero", kLimit); !endless)
        std::println("{}", endless.error().message());   // File too large

    // A failure is an error code, never an exception.
    if (const auto missing = System::readFile(folder->path() / "missing.txt"); !missing)
        std::println("{}", missing.error().message());   // No such file or directory

    return EXIT_SUCCESS;
}
