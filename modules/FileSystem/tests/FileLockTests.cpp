#include <NVLib/FileSystem/FileLock.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

#include <gtest/gtest.h>

#include <cstdlib>
#include <expected>
#include <filesystem>
#include <optional>
#include <system_error>
#include <utility>

namespace Fs = NVLib::FileSystem;

namespace {

    /// The error of `result`, or no error when it holds a value.
    template <typename T>
    std::error_code errorOf(const std::expected<T, std::error_code>& result)
    {
        return result ? std::error_code() : result.error();
    }

    /// Whether the lock on `path` is free now, for an exclusive holder.
    bool isFree(const std::filesystem::path& path)
    {
        return Fs::FileLock::tryLock(path).has_value();
    }

    /// The exit code of a child process that tries to lock `path`: 0 when it takes the lock, 1 when another holder keeps it.
    [[noreturn]] void tryLockInAChild(const std::filesystem::path& path)
    {
        // NOLINTNEXTLINE(concurrency-mt-unsafe): the child of a death test runs alone
        std::exit(errorOf(Fs::FileLock::tryLock(path)) == std::errc::operation_would_block ? 1 : 0);
    }

}

// ── lock() and tryLock() ────────────────────────────────────────────────────────────────────────

TEST(FileSystemFileLockTests, HoldsTheLockUntilTheEndOfTheScope)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "app.lock";
    {
        const auto lock = Fs::FileLock::lock(path);
        ASSERT_TRUE(lock) << lock.error().message();
        EXPECT_EQ(errorOf(Fs::FileLock::tryLock(path)), std::errc::operation_would_block);
        EXPECT_EQ(errorOf(Fs::FileLock::tryLock(path, Fs::LockMode::Shared)), std::errc::operation_would_block);
    }
    EXPECT_TRUE(isFree(path));
}

TEST(FileSystemFileLockTests, CreatesTheLockFileEmptyAndNeverRemovesIt)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "app.lock";
    {
        const auto lock = Fs::FileLock::lock(path);
        ASSERT_TRUE(lock) << lock.error().message();
        EXPECT_TRUE(std::filesystem::is_regular_file(path));
    }
    std::error_code error;
    EXPECT_TRUE(std::filesystem::is_regular_file(path));
    EXPECT_EQ(std::filesystem::file_size(path, error), 0U);
}

TEST(FileSystemFileLockTests, SharesASharedLockAndExcludesAnExclusiveOne)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "cache.lock";
    {
        const auto first = Fs::FileLock::lock(path, Fs::LockMode::Shared);
        const auto second = Fs::FileLock::tryLock(path, Fs::LockMode::Shared);
        ASSERT_TRUE(first && second);
        EXPECT_EQ(errorOf(Fs::FileLock::tryLock(path)), std::errc::operation_would_block);
    }
    EXPECT_TRUE(isFree(path));
}

TEST(FileSystemFileLockTests, ExcludesAnotherProcess)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "app.lock";
    {
        const auto lock = Fs::FileLock::lock(path);
        ASSERT_TRUE(lock) << lock.error().message();
        EXPECT_EXIT(tryLockInAChild(path), testing::ExitedWithCode(1), "");
    }
    EXPECT_EXIT(tryLockInAChild(path), testing::ExitedWithCode(0), "");
}

TEST(FileSystemFileLockTests, ReportsAMissingFolderOrADirectory)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();

    EXPECT_EQ(errorOf(Fs::FileLock::lock(folder->path() / "missing" / "app.lock")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(Fs::FileLock::tryLock(folder->path() / "missing" / "app.lock")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(Fs::FileLock::lock(folder->path())), std::errc::is_a_directory);
}

// ── Moves ───────────────────────────────────────────────────────────────────────────────────────

TEST(FileSystemFileLockTests, AMoveKeepsTheLock)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "app.lock";

    std::optional<Fs::FileLock> target;
    {
        auto source = Fs::FileLock::lock(path);
        ASSERT_TRUE(source) << source.error().message();
        target.emplace(std::move(*source));
    }
    EXPECT_FALSE(isFree(path));
    target.reset();
    EXPECT_TRUE(isFree(path));
}

TEST(FileSystemFileLockTests, AMoveAssignmentReleasesTheLockItHeld)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path firstPath = folder->path() / "first.lock";
    const std::filesystem::path secondPath = folder->path() / "second.lock";

    auto first = Fs::FileLock::lock(firstPath);
    auto second = Fs::FileLock::lock(secondPath);
    ASSERT_TRUE(first && second);

    *first = std::move(*second);
    EXPECT_TRUE(isFree(firstPath));
    EXPECT_FALSE(isFree(secondPath));
}
