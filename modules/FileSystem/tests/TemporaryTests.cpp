#include <NVLib/FileSystem/Temporary.hpp>
#include <NVLib/FileSystem/File.hpp>
#include <NVLib/System/Environment.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace Fs = NVLib::FileSystem;
namespace System = NVLib::System;

namespace {

    using Names = std::vector<std::string>;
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

    /// The names in `folder`, sorted: shows a temporary file left behind.
    Names namesIn(const std::filesystem::path& folder)
    {
        Names names;
        std::error_code error;
        for (const auto& entry : std::filesystem::directory_iterator(folder, error))
            names.push_back(entry.path().filename().string());
        std::ranges::sort(names);
        return names;
    }

}

// ── TemporaryDirectory ──────────────────────────────────────────────────────────────────────────

TEST(FileSystemTemporaryTests, CreatesAPrivateDirectoryInTheTemporaryFolder)
{
    const auto directory = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(directory) << directory.error().message();

    const std::filesystem::path& path = directory->path();
    EXPECT_TRUE(std::filesystem::is_directory(path));
    EXPECT_TRUE(isInTemporaryFolder(path));
    EXPECT_EQ(permissions(path), Perms::owner_all);
}

TEST(FileSystemTemporaryTests, NamesTheDirectoryWithThePrefixAndRandomCharacters)
{
    const auto named = Fs::TemporaryDirectory::create({.prefix = "my-app."});
    ASSERT_TRUE(named) << named.error().message();
    const std::string name = named->path().filename().string();
    EXPECT_TRUE(name.starts_with("my-app."));
    EXPECT_EQ(name.size(), std::string_view("my-app.").size() + kRandomLength);

    const auto byDefault = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(byDefault) << byDefault.error().message();
    EXPECT_TRUE(byDefault->path().filename().string().starts_with("nvlib-"));

    const auto unnamed = Fs::TemporaryDirectory::create({.prefix = ""});
    ASSERT_TRUE(unnamed) << unnamed.error().message();
    EXPECT_EQ(unnamed->path().filename().string().size(), kRandomLength);
}

TEST(FileSystemTemporaryTests, GivesEachDirectoryItsOwnPath)
{
    const auto first = Fs::TemporaryDirectory::create();
    const auto second = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(first && second);
    EXPECT_NE(first->path(), second->path());
}

TEST(FileSystemTemporaryTests, RemovesTheDirectoryAndItsContentAtTheEndOfTheScope)
{
    std::filesystem::path path;
    {
        const auto directory = Fs::TemporaryDirectory::create();
        ASSERT_TRUE(directory) << directory.error().message();
        path = directory->path();

        std::error_code error;
        ASSERT_TRUE(std::filesystem::create_directories(path / "sub" / "deeper", error)) << error.message();
        writeText(path / "file.txt", "text");
        writeText(path / "sub" / "deeper" / "file.txt", "text");
    }
    EXPECT_FALSE(isOnDisk(path));
}

TEST(FileSystemTemporaryTests, RemovesASymbolicLinkWithoutFollowingIt)
{
    const auto outside = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(outside) << outside.error().message();
    writeText(outside->path() / "kept.txt", "kept");
    {
        const auto directory = Fs::TemporaryDirectory::create();
        ASSERT_TRUE(directory) << directory.error().message();
        std::error_code error;
        std::filesystem::create_directory_symlink(outside->path(), directory->path() / "link", error);
        ASSERT_FALSE(error) << error.message();
    }
    EXPECT_TRUE(isOnDisk(outside->path() / "kept.txt"));
}

TEST(FileSystemTemporaryTests, IgnoresADirectoryAlreadyRemoved)
{
    const auto directory = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(directory) << directory.error().message();

    std::error_code error;
    std::filesystem::remove(directory->path(), error);
    ASSERT_FALSE(error) << error.message();
    EXPECT_FALSE(isOnDisk(directory->path()));   // the destructor then has nothing to remove, and reports nothing
}

TEST(FileSystemTemporaryTests, KeepsAReleasedDirectory)
{
    std::filesystem::path path;
    {
        auto directory = Fs::TemporaryDirectory::create();
        ASSERT_TRUE(directory) << directory.error().message();
        path = directory->release();
        EXPECT_TRUE(directory->path().empty());
    }
    EXPECT_TRUE(std::filesystem::is_directory(path));

    std::error_code error;
    std::filesystem::remove(path, error);
    EXPECT_FALSE(error) << error.message();
}

TEST(FileSystemTemporaryTests, AMovedFromDirectoryRemovesNothing)
{
    std::optional<Fs::TemporaryDirectory> target;
    {
        auto source = Fs::TemporaryDirectory::create();
        ASSERT_TRUE(source) << source.error().message();
        target.emplace(std::move(*source));
    }
    ASSERT_TRUE(target.has_value());
    EXPECT_TRUE(std::filesystem::is_directory(target->path()));
}

TEST(FileSystemTemporaryTests, AMoveAssignmentRemovesTheDirectoryItOwned)
{
    auto first = Fs::TemporaryDirectory::create();
    auto second = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(first && second);
    const std::filesystem::path firstPath = first->path();
    const std::filesystem::path secondPath = second->path();

    *first = std::move(*second);
    EXPECT_FALSE(isOnDisk(firstPath));
    EXPECT_EQ(first->path(), secondPath);
    EXPECT_TRUE(std::filesystem::is_directory(secondPath));
}

TEST(FileSystemTemporaryTests, RefusesAPrefixWithASlashOrANul)
{
    EXPECT_EQ(errorOf(Fs::TemporaryDirectory::create({.prefix = "a/b"})), std::errc::invalid_argument);
    EXPECT_EQ(errorOf(Fs::TemporaryDirectory::create({.prefix = "/"})), std::errc::invalid_argument);
    EXPECT_EQ(errorOf(Fs::TemporaryDirectory::create({.prefix = std::string_view("a\0b", 3)})), std::errc::invalid_argument);
}

TEST(FileSystemTemporaryTests, ReportsAMissingTemporaryFolder)
{
    const std::optional<std::string> previous = System::getEnv("TMPDIR");
    ASSERT_TRUE(System::setEnv("TMPDIR", "/nonexistent/nvlib-test"));

    const auto directory = Fs::TemporaryDirectory::create();
    const auto file = Fs::TemporaryFile::create();

    EXPECT_TRUE(previous ? System::setEnv("TMPDIR", *previous) : System::unsetEnv("TMPDIR"));
    EXPECT_TRUE(errorOf(directory));
    EXPECT_TRUE(errorOf(file));
}

TEST(FileSystemTemporaryTests, CreatesADirectoryInTheGivenFolder)
{
    const auto parent = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(parent) << parent.error().message();

    const auto directory = Fs::TemporaryDirectory::create({.folder = parent->path(), .prefix = "build-"});
    ASSERT_TRUE(directory) << directory.error().message();
    EXPECT_EQ(directory->path().parent_path(), parent->path());
    EXPECT_TRUE(directory->path().filename().string().starts_with("build-"));
    EXPECT_TRUE(std::filesystem::is_directory(directory->path()));
}

TEST(FileSystemTemporaryTests, GivesAnAbsolutePathInARelativeFolder)
{
    const auto parent = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(parent) << parent.error().message();

    std::error_code error;
    const std::filesystem::path previous = std::filesystem::current_path(error);
    std::filesystem::current_path(parent->path(), error);
    ASSERT_FALSE(error) << error.message();
    const auto directory = Fs::TemporaryDirectory::create({.folder = "."});
    const auto file = Fs::TemporaryFile::create({.folder = "."});
    std::filesystem::current_path(previous, error);   // the paths stay right in another current folder

    ASSERT_TRUE(directory && file);
    EXPECT_TRUE(directory->path().is_absolute());
    EXPECT_TRUE(file->path().is_absolute());
    EXPECT_TRUE(std::filesystem::is_directory(directory->path()));
    EXPECT_TRUE(std::filesystem::is_regular_file(file->path()));
    EXPECT_TRUE(std::filesystem::equivalent(directory->path().parent_path(), parent->path(), error));
}

TEST(FileSystemTemporaryTests, ReportsAMissingFolder)
{
    const auto parent = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(parent) << parent.error().message();
    const std::filesystem::path missing = parent->path() / "missing";

    EXPECT_EQ(errorOf(Fs::TemporaryDirectory::create({.folder = missing})), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(Fs::TemporaryFile::create({.folder = missing})), std::errc::no_such_file_or_directory);
}

// ── TemporaryFile ───────────────────────────────────────────────────────────────────────────────

TEST(FileSystemTemporaryTests, CreatesAnEmptyPrivateFileWithItsSuffix)
{
    const auto file = Fs::TemporaryFile::create({.prefix = "report-", .suffix = ".json"});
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

TEST(FileSystemTemporaryTests, NamesTheFileWithTheDefaultPrefixAndNoSuffix)
{
    const auto file = Fs::TemporaryFile::create();
    ASSERT_TRUE(file) << file.error().message();
    const std::string name = file->path().filename().string();
    EXPECT_TRUE(name.starts_with("nvlib-"));
    EXPECT_EQ(name.size(), std::string_view("nvlib-").size() + kRandomLength);
}

TEST(FileSystemTemporaryTests, GivesEachFileItsOwnPath)
{
    const auto first = Fs::TemporaryFile::create({.prefix = "same-", .suffix = ".txt"});
    const auto second = Fs::TemporaryFile::create({.prefix = "same-", .suffix = ".txt"});
    ASSERT_TRUE(first && second);
    EXPECT_NE(first->path(), second->path());
}

TEST(FileSystemTemporaryTests, RemovesTheFileAtTheEndOfTheScope)
{
    std::filesystem::path path;
    {
        const auto file = Fs::TemporaryFile::create();
        ASSERT_TRUE(file) << file.error().message();
        path = file->path();
        writeText(path, "text");
    }
    EXPECT_FALSE(isOnDisk(path));
}

TEST(FileSystemTemporaryTests, KeepsAReleasedFile)
{
    std::filesystem::path path;
    {
        auto file = Fs::TemporaryFile::create();
        ASSERT_TRUE(file) << file.error().message();
        path = file->release();
        EXPECT_TRUE(file->path().empty());
    }
    EXPECT_TRUE(std::filesystem::is_regular_file(path));

    std::error_code error;
    std::filesystem::remove(path, error);
    EXPECT_FALSE(error) << error.message();
}

TEST(FileSystemTemporaryTests, AMovedFromFileRemovesNothing)
{
    std::optional<Fs::TemporaryFile> target;
    {
        auto source = Fs::TemporaryFile::create();
        ASSERT_TRUE(source) << source.error().message();
        target.emplace(std::move(*source));
    }
    ASSERT_TRUE(target.has_value());
    EXPECT_TRUE(std::filesystem::is_regular_file(target->path()));
}

TEST(FileSystemTemporaryTests, AMoveAssignmentRemovesTheFileItOwned)
{
    auto first = Fs::TemporaryFile::create();
    auto second = Fs::TemporaryFile::create();
    ASSERT_TRUE(first && second);
    const std::filesystem::path firstPath = first->path();
    const std::filesystem::path secondPath = second->path();

    *first = std::move(*second);
    EXPECT_FALSE(isOnDisk(firstPath));
    EXPECT_EQ(first->path(), secondPath);
    EXPECT_TRUE(std::filesystem::is_regular_file(secondPath));
}

TEST(FileSystemTemporaryTests, RefusesAPrefixOrASuffixWithASlashOrANul)
{
    EXPECT_EQ(errorOf(Fs::TemporaryFile::create({.prefix = "a/b"})), std::errc::invalid_argument);
    EXPECT_EQ(errorOf(Fs::TemporaryFile::create({.prefix = "ok-", .suffix = "a/b"})), std::errc::invalid_argument);
    EXPECT_EQ(errorOf(Fs::TemporaryFile::create({.prefix = std::string_view("a\0b", 3)})), std::errc::invalid_argument);
    EXPECT_EQ(errorOf(Fs::TemporaryFile::create({.prefix = "ok-", .suffix = std::string_view(".a\0b", 4)})), std::errc::invalid_argument);
}

TEST(FileSystemTemporaryTests, ReportsANameTooLong)
{
    const std::string longPrefix(300, 'x');   // beyond the 255 bytes of a file name
    EXPECT_EQ(errorOf(Fs::TemporaryDirectory::create({.prefix = longPrefix})), std::errc::filename_too_long);
    EXPECT_EQ(errorOf(Fs::TemporaryFile::create({.prefix = longPrefix})), std::errc::filename_too_long);
}

TEST(FileSystemTemporaryTests, CreatesAFileInTheGivenFolder)
{
    const auto parent = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(parent) << parent.error().message();

    const auto file = Fs::TemporaryFile::create({.folder = parent->path(), .suffix = ".png"});
    ASSERT_TRUE(file) << file.error().message();
    EXPECT_EQ(file->path().parent_path(), parent->path());
    EXPECT_TRUE(file->path().filename().string().ends_with(".png"));
    EXPECT_TRUE(std::filesystem::is_regular_file(file->path()));
}

// ── TemporaryFile::persist() ────────────────────────────────────────────────────────────────────

TEST(FileSystemTemporaryTests, PersistsTheFileOverItsDestination)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path destination = folder->path() / "report.json";
    {
        auto file = Fs::TemporaryFile::create({.folder = folder->path()});
        ASSERT_TRUE(file) << file.error().message();
        writeText(file->path(), R"({"total": 3})");

        ASSERT_TRUE(file->persist(destination, Perms::owner_read | Perms::owner_write));
        EXPECT_TRUE(file->path().empty());
    }
    EXPECT_EQ(Fs::readFile(destination), R"({"total": 3})");
    EXPECT_EQ(permissions(destination), Perms::owner_read | Perms::owner_write);
    EXPECT_EQ(namesIn(folder->path()), (Names{"report.json"}));
}

TEST(FileSystemTemporaryTests, PersistKeepsThePermissionsOfTheReplacedFile)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path destination = folder->path() / "settings.json";
    ASSERT_TRUE(Fs::writeFile(destination, "old"));
    std::error_code error;
    std::filesystem::permissions(destination, Perms::owner_read | Perms::owner_write | Perms::group_read, error);
    ASSERT_FALSE(error) << error.message();

    auto file = Fs::TemporaryFile::create({.folder = folder->path()});
    ASSERT_TRUE(file) << file.error().message();
    writeText(file->path(), "new");
    ASSERT_TRUE(file->persist(destination));

    EXPECT_EQ(Fs::readFile(destination), "new");
    EXPECT_EQ(permissions(destination), Perms::owner_read | Perms::owner_write | Perms::group_read);
}

TEST(FileSystemTemporaryTests, AFailedPersistKeepsTheFileForAnotherTry)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();

    auto file = Fs::TemporaryFile::create({.folder = folder->path()});
    ASSERT_TRUE(file) << file.error().message();
    writeText(file->path(), "content");

    EXPECT_EQ(errorOf(file->persist(folder->path() / "missing" / "out.txt")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(file->persist(folder->path())), std::errc::is_a_directory);
    EXPECT_TRUE(std::filesystem::is_regular_file(file->path()));

    ASSERT_TRUE(file->persist(folder->path() / "out.txt"));
    EXPECT_EQ(Fs::readFile(folder->path() / "out.txt"), "content");
}

TEST(FileSystemTemporaryTests, PersistRefusesALinkPutInPlaceOfTheFile)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path target = folder->path() / "target.txt";
    ASSERT_TRUE(Fs::writeFile(target, "target", Perms::owner_read | Perms::owner_write));

    auto file = Fs::TemporaryFile::create({.folder = folder->path()});
    ASSERT_TRUE(file) << file.error().message();
    std::error_code error;
    std::filesystem::remove(file->path(), error);
    std::filesystem::create_symlink(target, file->path(), error);
    ASSERT_FALSE(error) << error.message();

    EXPECT_EQ(errorOf(file->persist(folder->path() / "out.txt", Perms::owner_all)), std::errc::too_many_symbolic_link_levels);
    EXPECT_EQ(permissions(target), Perms::owner_read | Perms::owner_write);
    EXPECT_FALSE(isOnDisk(folder->path() / "out.txt"));
}

TEST(FileSystemTemporaryTests, AMovedFromFileCannotBePersisted)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();

    auto source = Fs::TemporaryFile::create({.folder = folder->path()});
    ASSERT_TRUE(source) << source.error().message();
    const Fs::TemporaryFile target = std::move(*source);

    // NOLINTNEXTLINE(bugprone-use-after-move): what a moved-from object does is the point
    EXPECT_EQ(errorOf(source->persist(folder->path() / "out.txt")), std::errc::no_such_file_or_directory);
    EXPECT_TRUE(std::filesystem::is_regular_file(target.path()));
}
