#include <NVLib/FileSystem/Directory.hpp>
#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <expected>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace Fs = NVLib::FileSystem;

namespace {

    using Perms = std::filesystem::perms;

    /// The error of `result`, or no error when it holds a value.
    template <typename T>
    std::error_code errorOf(const std::expected<T, std::error_code>& result)
    {
        return result ? std::error_code() : result.error();
    }

    Perms permissionsOf(const std::filesystem::path& path)
    {
        std::error_code error;
        return std::filesystem::status(path, error).permissions();
    }

    /// Whether `path` exists, a broken symbolic link included.
    bool isOnDisk(const std::filesystem::path& path)
    {
        std::error_code error;
        return std::filesystem::exists(std::filesystem::symlink_status(path, error));
    }

    /// Whether this process is stopped by the permissions of the unreadable folder `folder`: not as root.
    bool permissionsApply(const std::filesystem::path& folder)
    {
        std::error_code error;
        static_cast<void>(std::filesystem::directory_iterator(folder, error));
        return static_cast<bool>(error);
    }

}

// ── createDirectories() ─────────────────────────────────────────────────────────────────────────

TEST(FileSystemDirectoryTests, CreatesAFolderAndItsMissingParents)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "a" / "b" / "c";

    ASSERT_TRUE(Fs::createDirectories(path));
    EXPECT_TRUE(std::filesystem::is_directory(path));
}

TEST(FileSystemDirectoryTests, GivesEachFolderItCreatesItsPermissions)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();

    ASSERT_TRUE(Fs::createDirectories(folder->path() / "private" / "keys", Perms::owner_all));
    EXPECT_EQ(permissionsOf(folder->path() / "private"), Perms::owner_all);
    EXPECT_EQ(permissionsOf(folder->path() / "private" / "keys"), Perms::owner_all);
}

TEST(FileSystemDirectoryTests, KeepsAnExistingFolderAsItIs)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const Perms before = permissionsOf(folder->path());

    ASSERT_TRUE(Fs::createDirectories(folder->path(), Perms::owner_read | Perms::owner_exec));
    ASSERT_TRUE(Fs::createDirectories(folder->path() / "sub" / ""));   // a trailing separator
    ASSERT_TRUE(Fs::createDirectories(folder->path() / "sub"));
    EXPECT_EQ(permissionsOf(folder->path()), before);
    EXPECT_TRUE(std::filesystem::is_directory(folder->path() / "sub"));
}

TEST(FileSystemDirectoryTests, GoesThroughALinkToAFolder)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    std::error_code error;
    std::filesystem::create_directory(folder->path() / "real", error);
    std::filesystem::create_directory_symlink(folder->path() / "real", folder->path() / "link", error);
    ASSERT_FALSE(error) << error.message();

    ASSERT_TRUE(Fs::createDirectories(folder->path() / "link" / "inside"));
    EXPECT_TRUE(std::filesystem::is_directory(folder->path() / "real" / "inside"));
}

TEST(FileSystemDirectoryTests, ReportsAFileInTheWay)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    ASSERT_TRUE(Fs::writeFile(folder->path() / "file", "text"));

    EXPECT_EQ(errorOf(Fs::createDirectories(folder->path() / "file")), std::errc::not_a_directory);
    EXPECT_EQ(errorOf(Fs::createDirectories(folder->path() / "file" / "sub")), std::errc::not_a_directory);
    EXPECT_EQ(errorOf(Fs::createDirectories("")), std::errc::no_such_file_or_directory);
}

TEST(FileSystemDirectoryTests, ReportsAFolderItMayNotWriteIn)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    std::error_code error;
    std::filesystem::permissions(folder->path(), Perms::owner_read | Perms::owner_exec, error);
    ASSERT_FALSE(error) << error.message();
    const bool enforced = !std::ofstream(folder->path() / "probe").is_open();

    const auto created = Fs::createDirectories(folder->path() / "sub");
    std::filesystem::remove(folder->path() / "probe", error);
    std::filesystem::permissions(folder->path(), Perms::owner_all, error);   // so that the folder can be removed
    if (!enforced)
        GTEST_SKIP() << "permissions are not enforced here (root, or a file system without them)";

    EXPECT_EQ(errorOf(created), std::errc::permission_denied);
}

// ── directorySize() ─────────────────────────────────────────────────────────────────────────────

TEST(FileSystemDirectoryTests, AddsTheSizesOfTheFilesAtEveryDepth)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    ASSERT_TRUE(Fs::createDirectories(folder->path() / "a" / "b"));
    ASSERT_TRUE(Fs::writeFile(folder->path() / "one", "1"));
    ASSERT_TRUE(Fs::writeFile(folder->path() / "a" / "ten", "0123456789"));
    ASSERT_TRUE(Fs::writeFile(folder->path() / "a" / "b" / "hundred", std::string(100, 'x')));
    ASSERT_TRUE(Fs::writeFile(folder->path() / "a" / "b" / "empty", ""));

    EXPECT_EQ(Fs::directorySize(folder->path()), std::uintmax_t{111});
    EXPECT_EQ(Fs::directorySize(folder->path() / "a" / "b"), std::uintmax_t{100});
}

TEST(FileSystemDirectoryTests, MeasuresAnEmptyFolderAsZero)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    EXPECT_EQ(Fs::directorySize(folder->path()), std::uintmax_t{0});
}

TEST(FileSystemDirectoryTests, NeverFollowsALinkWhenMeasuring)
{
    const auto folder = Fs::TemporaryDirectory::create();
    const auto outside = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder && outside);
    ASSERT_TRUE(Fs::writeFile(outside->path() / "big", std::string(1000, 'x')));
    ASSERT_TRUE(Fs::writeFile(folder->path() / "small", "abc"));
    std::error_code error;
    std::filesystem::create_symlink(outside->path() / "big", folder->path() / "to-file", error);
    std::filesystem::create_directory_symlink(outside->path(), folder->path() / "to-folder", error);
    ASSERT_FALSE(error) << error.message();

    EXPECT_EQ(Fs::directorySize(folder->path()), std::uintmax_t{3});
}

TEST(FileSystemDirectoryTests, ReportsAFolderItCannotMeasure)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    ASSERT_TRUE(Fs::writeFile(folder->path() / "file", "text"));

    EXPECT_EQ(errorOf(Fs::directorySize(folder->path() / "missing")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(Fs::directorySize(folder->path() / "file")), std::errc::not_a_directory);
}

TEST(FileSystemDirectoryTests, ReportsASubFolderItCannotRead)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path locked = folder->path() / "locked";
    ASSERT_TRUE(Fs::createDirectories(locked, Perms::none));

    const auto size = Fs::directorySize(folder->path());
    const bool enforced = permissionsApply(locked);
    std::error_code error;
    std::filesystem::permissions(locked, Perms::owner_all, error);   // so that the folder can be removed
    if (!enforced)
        GTEST_SKIP() << "permissions are not enforced here (root, or a file system without them)";

    EXPECT_EQ(errorOf(size), std::errc::permission_denied);   // a size too small is never given as right
}

// ── clearDirectory() ────────────────────────────────────────────────────────────────────────────

TEST(FileSystemDirectoryTests, EmptiesTheFolderAndKeepsIt)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path cache = folder->path() / "cache";
    ASSERT_TRUE(Fs::createDirectories(cache / "a" / "b", Perms::owner_all));
    ASSERT_TRUE(Fs::writeFile(cache / "one", "1"));
    ASSERT_TRUE(Fs::writeFile(cache / "a" / "b" / "two", "2"));

    EXPECT_EQ(Fs::clearDirectory(cache), std::uintmax_t{4});   // one, a, a/b, a/b/two
    EXPECT_TRUE(std::filesystem::is_directory(cache));
    EXPECT_TRUE(std::filesystem::is_empty(cache));
    EXPECT_EQ(permissionsOf(cache), Perms::owner_all);
    EXPECT_EQ(Fs::clearDirectory(cache), std::uintmax_t{0});
}

TEST(FileSystemDirectoryTests, RemovesALinkNotItsTarget)
{
    const auto folder = Fs::TemporaryDirectory::create();
    const auto outside = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder && outside);
    ASSERT_TRUE(Fs::writeFile(outside->path() / "kept", "kept"));
    std::error_code error;
    std::filesystem::create_directory_symlink(outside->path(), folder->path() / "link", error);
    ASSERT_FALSE(error) << error.message();

    EXPECT_EQ(Fs::clearDirectory(folder->path()), std::uintmax_t{1});
    EXPECT_FALSE(isOnDisk(folder->path() / "link"));
    EXPECT_EQ(Fs::readFile(outside->path() / "kept"), "kept");
}

TEST(FileSystemDirectoryTests, ReportsAFolderItCannotClear)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    ASSERT_TRUE(Fs::writeFile(folder->path() / "file", "text"));

    EXPECT_EQ(errorOf(Fs::clearDirectory(folder->path() / "missing")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(Fs::clearDirectory(folder->path() / "file")), std::errc::not_a_directory);
    EXPECT_TRUE(isOnDisk(folder->path() / "file"));
}
