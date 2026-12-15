/// @file
/// @brief A lock shared by processes with NVLib::FileSystem::FileLock: one instance of an application, readers and a writer.

#include <NVLib/FileSystem/FileLock.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

#include <cstdlib>
#include <filesystem>
#include <print>

namespace Fs = NVLib::FileSystem;

int main()
{
    // The lock file of the example, in a scratch folder removed at the end.
    const auto folder = Fs::TemporaryDirectory::create({.prefix = "lock-example-"});
    if (!folder)
        return EXIT_FAILURE;
    const std::filesystem::path path = folder->path() / "app.lock";

    // One instance: the first holder keeps the lock, a second one is refused at once instead of waiting.
    {
        const auto instance = Fs::FileLock::tryLock(path);
        std::println("first: {}", instance.has_value());   // first: true
        if (const auto second = Fs::FileLock::tryLock(path); !second)
            std::println("second: {}", second.error().message());   // second: Resource temporarily unavailable
    }
    // Released at the end of its scope, or when the process ends, even by a crash.
    std::println("free again: {}", Fs::FileLock::tryLock(path).has_value());   // free again: true

    // Readers share the lock; a writer waits for them with lock(), or is refused with tryLock().
    const auto reader = Fs::FileLock::lock(path, Fs::LockMode::Shared);
    const auto otherReader = Fs::FileLock::tryLock(path, Fs::LockMode::Shared);
    const auto writer = Fs::FileLock::tryLock(path, Fs::LockMode::Exclusive);
    std::println("readers: {}, writer: {}", reader && otherReader, writer.has_value());   // readers: true, writer: false

    return EXIT_SUCCESS;
}
