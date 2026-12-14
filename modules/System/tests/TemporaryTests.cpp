#include <NVLib/System/Temporary.hpp>
#include <NVLib/System/Environment.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <expected>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace System = NVLib::System;

namespace {

    using Perms = std::filesystem::perms;

    constexpr std::size_t kRandomLength = 6;   // the characters the system adds to the prefix

    /// The error of `result`, or no error when it holds a value.
    template <typename T>
    std::error_code errorOf(const std::expected<T, std::error_code>& result)
    {
        return result ? std::error_code() : result.error();
    }

    /// Whether `path` exists, a broken symbolic link included.
    bool isOnDisk(const std::filesystem::path& path)
    {
        std::error_code error;
        return std::filesystem::exists(std::filesystem::symlink_status(path, error));
    }

    Perms permissions(const std::filesystem::path& path)
    {
        std::error_code error;
        return std::filesystem::status(path, error).permissions();
    }

    /// Whether `path` is right inside the temporary folder.
    bool isInTemporaryFolder(const std::filesystem::path& path)
    {
        std::error_code error;
        return std::filesystem::equivalent(path.parent_path(), std::filesystem::temp_directory_path(error), error);
    }

    void writeText(const std::filesystem::path& path, std::string_view text)
    {
        std::ofstream(path) << text;
    }

}

// ── TemporaryDirectory ──────────────────────────────────────────────────────────────────────────

TEST(SystemTemporaryTests, CreatesAPrivateDirectoryInTheTemporaryFolder)
{
    const auto directory = System::TemporaryDirectory::create();
    ASSERT_TRUE(directory) << directory.error().message();

    const std::filesystem::path& path = directory->path();
    EXPECT_TRUE(std::filesystem::is_directory(path));
    EXPECT_TRUE(isInTemporaryFolder(path));
    EXPECT_EQ(permissions(path), Perms::owner_all);
}

TEST(SystemTemporaryTests, NamesTheDirectoryWithThePrefixAndRandomCharacters)
{
    const auto named = System::TemporaryDirectory::create("my-app.");
    ASSERT_TRUE(named) << named.error().message();
    const std::string name = named->path().filename().string();
    EXPECT_TRUE(name.starts_with("my-app."));
    EXPECT_EQ(name.size(), std::string_view("my-app.").size() + kRandomLength);

    const auto byDefault = System::TemporaryDirectory::create();
    ASSERT_TRUE(byDefault) << byDefault.error().message();
    EXPECT_TRUE(byDefault->path().filename().string().starts_with("nvlib-"));

    const auto unnamed = System::TemporaryDirectory::create("");
    ASSERT_TRUE(unnamed) << unnamed.error().message();
    EXPECT_EQ(unnamed->path().filename().string().size(), kRandomLength);
}

TEST(SystemTemporaryTests, GivesEachDirectoryItsOwnPath)
{
    const auto first = System::TemporaryDirectory::create();
    const auto second = System::TemporaryDirectory::create();
    ASSERT_TRUE(first && second);
    EXPECT_NE(first->path(), second->path());
}

TEST(SystemTemporaryTests, RemovesTheDirectoryAndItsContentAtTheEndOfTheScope)
{
    std::filesystem::path path;
    {
        const auto directory = System::TemporaryDirectory::create();
        ASSERT_TRUE(directory) << directory.error().message();
        path = directory->path();

        std::error_code error;
        ASSERT_TRUE(std::filesystem::create_directories(path / "sub" / "deeper", error)) << error.message();
        writeText(path / "file.txt", "text");
        writeText(path / "sub" / "deeper" / "file.txt", "text");
    }
    EXPECT_FALSE(isOnDisk(path));
}

TEST(SystemTemporaryTests, RemovesASymbolicLinkWithoutFollowingIt)
{
    const auto outside = System::TemporaryDirectory::create();
    ASSERT_TRUE(outside) << outside.error().message();
    writeText(outside->path() / "kept.txt", "kept");
    {
        const auto directory = System::TemporaryDirectory::create();
        ASSERT_TRUE(directory) << directory.error().message();
        std::error_code error;
        std::filesystem::create_directory_symlink(outside->path(), directory->path() / "link", error);
        ASSERT_FALSE(error) << error.message();
    }
    EXPECT_TRUE(isOnDisk(outside->path() / "kept.txt"));
}

TEST(SystemTemporaryTests, IgnoresADirectoryAlreadyRemoved)
{
    const auto directory = System::TemporaryDirectory::create();
    ASSERT_TRUE(directory) << directory.error().message();

    std::error_code error;
    std::filesystem::remove(directory->path(), error);
    ASSERT_FALSE(error) << error.message();
    EXPECT_FALSE(isOnDisk(directory->path()));   // the destructor then has nothing to remove, and reports nothing
}

TEST(SystemTemporaryTests, KeepsAReleasedDirectory)
{
    std::filesystem::path path;
    {
        auto directory = System::TemporaryDirectory::create();
        ASSERT_TRUE(directory) << directory.error().message();
        path = directory->release();
        EXPECT_TRUE(directory->path().empty());
    }
    EXPECT_TRUE(std::filesystem::is_directory(path));

    std::error_code error;
    std::filesystem::remove(path, error);
    EXPECT_FALSE(error) << error.message();
}

TEST(SystemTemporaryTests, AMovedFromDirectoryRemovesNothing)
{
    std::optional<System::TemporaryDirectory> target;
    {
        auto source = System::TemporaryDirectory::create();
        ASSERT_TRUE(source) << source.error().message();
        target.emplace(std::move(*source));
    }
    ASSERT_TRUE(target.has_value());
    EXPECT_TRUE(std::filesystem::is_directory(target->path()));
}

TEST(SystemTemporaryTests, AMoveAssignmentRemovesTheDirectoryItOwned)
{
    auto first = System::TemporaryDirectory::create();
    auto second = System::TemporaryDirectory::create();
    ASSERT_TRUE(first && second);
    const std::filesystem::path firstPath = first->path();
    const std::filesystem::path secondPath = second->path();

    *first = std::move(*second);
    EXPECT_FALSE(isOnDisk(firstPath));
    EXPECT_EQ(first->path(), secondPath);
    EXPECT_TRUE(std::filesystem::is_directory(secondPath));
}

TEST(SystemTemporaryTests, RefusesAPrefixWithASlashOrANul)
{
    EXPECT_EQ(errorOf(System::TemporaryDirectory::create("a/b")), std::errc::invalid_argument);
    EXPECT_EQ(errorOf(System::TemporaryDirectory::create("/")), std::errc::invalid_argument);
    EXPECT_EQ(errorOf(System::TemporaryDirectory::create(std::string_view("a\0b", 3))), std::errc::invalid_argument);
}

TEST(SystemTemporaryTests, ReportsAMissingTemporaryFolder)
{
    const std::optional<std::string> previous = System::getEnv("TMPDIR");
    ASSERT_TRUE(System::setEnv("TMPDIR", "/nonexistent/nvlib-test"));

    const auto directory = System::TemporaryDirectory::create();
    const auto file = System::TemporaryFile::create();

    EXPECT_TRUE(previous ? System::setEnv("TMPDIR", *previous) : System::unsetEnv("TMPDIR"));
    EXPECT_TRUE(errorOf(directory));
    EXPECT_TRUE(errorOf(file));
}

// ── TemporaryFile ───────────────────────────────────────────────────────────────────────────────

TEST(SystemTemporaryTests, CreatesAnEmptyPrivateFileWithItsSuffix)
{
    const auto file = System::TemporaryFile::create("report-", ".json");
    ASSERT_TRUE(file) << file.error().message();

    const std::filesystem::path& path = file->path();
    const std::string name = path.filename().string();
    EXPECT_TRUE(name.starts_with("report-"));
    EXPECT_TRUE(name.ends_with(".json"));
    EXPECT_EQ(name.size(), std::string_view("report-.json").size() + kRandomLength);

    std::error_code error;
    EXPECT_TRUE(std::filesystem::is_regular_file(path));
    EXPECT_EQ(std::filesystem::file_size(path, error), 0U);
    EXPECT_EQ(permissions(path), Perms::owner_read | Perms::owner_write);
    EXPECT_TRUE(isInTemporaryFolder(path));
}

TEST(SystemTemporaryTests, NamesTheFileWithTheDefaultPrefixAndNoSuffix)
{
    const auto file = System::TemporaryFile::create();
    ASSERT_TRUE(file) << file.error().message();
    const std::string name = file->path().filename().string();
    EXPECT_TRUE(name.starts_with("nvlib-"));
    EXPECT_EQ(name.size(), std::string_view("nvlib-").size() + kRandomLength);
}

TEST(SystemTemporaryTests, GivesEachFileItsOwnPath)
{
    const auto first = System::TemporaryFile::create("same-", ".txt");
    const auto second = System::TemporaryFile::create("same-", ".txt");
    ASSERT_TRUE(first && second);
    EXPECT_NE(first->path(), second->path());
}

TEST(SystemTemporaryTests, RemovesTheFileAtTheEndOfTheScope)
{
    std::filesystem::path path;
    {
        const auto file = System::TemporaryFile::create();
        ASSERT_TRUE(file) << file.error().message();
        path = file->path();
        writeText(path, "text");
    }
    EXPECT_FALSE(isOnDisk(path));
}

TEST(SystemTemporaryTests, KeepsAReleasedFile)
{
    std::filesystem::path path;
    {
        auto file = System::TemporaryFile::create();
        ASSERT_TRUE(file) << file.error().message();
        path = file->release();
        EXPECT_TRUE(file->path().empty());
    }
    EXPECT_TRUE(std::filesystem::is_regular_file(path));

    std::error_code error;
    std::filesystem::remove(path, error);
    EXPECT_FALSE(error) << error.message();
}

TEST(SystemTemporaryTests, AMovedFromFileRemovesNothing)
{
    std::optional<System::TemporaryFile> target;
    {
        auto source = System::TemporaryFile::create();
        ASSERT_TRUE(source) << source.error().message();
        target.emplace(std::move(*source));
    }
    ASSERT_TRUE(target.has_value());
    EXPECT_TRUE(std::filesystem::is_regular_file(target->path()));
}

TEST(SystemTemporaryTests, AMoveAssignmentRemovesTheFileItOwned)
{
    auto first = System::TemporaryFile::create();
    auto second = System::TemporaryFile::create();
    ASSERT_TRUE(first && second);
    const std::filesystem::path firstPath = first->path();
    const std::filesystem::path secondPath = second->path();

    *first = std::move(*second);
    EXPECT_FALSE(isOnDisk(firstPath));
    EXPECT_EQ(first->path(), secondPath);
    EXPECT_TRUE(std::filesystem::is_regular_file(secondPath));
}

TEST(SystemTemporaryTests, RefusesAPrefixOrASuffixWithASlashOrANul)
{
    EXPECT_EQ(errorOf(System::TemporaryFile::create("a/b")), std::errc::invalid_argument);
    EXPECT_EQ(errorOf(System::TemporaryFile::create("ok-", "a/b")), std::errc::invalid_argument);
    EXPECT_EQ(errorOf(System::TemporaryFile::create(std::string_view("a\0b", 3))), std::errc::invalid_argument);
    EXPECT_EQ(errorOf(System::TemporaryFile::create("ok-", std::string_view(".a\0b", 4))), std::errc::invalid_argument);
}

TEST(SystemTemporaryTests, ReportsANameTooLong)
{
    const std::string longPrefix(300, 'x');   // beyond the 255 bytes of a file name
    EXPECT_EQ(errorOf(System::TemporaryDirectory::create(longPrefix)), std::errc::filename_too_long);
    EXPECT_EQ(errorOf(System::TemporaryFile::create(longPrefix)), std::errc::filename_too_long);
}
