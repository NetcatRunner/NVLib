#include <NVLib/System/File.hpp>
#include <NVLib/System/Temporary.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace System = NVLib::System;

namespace {

    using Names = std::vector<std::string>;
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

    /// The permissions an `std::ofstream` gives a new file: `0666` minus the umask.
    Perms usualPermissions(const std::filesystem::path& folder)
    {
        const std::filesystem::path probe = folder / "probe";
        std::ofstream(probe).close();
        const Perms permissions = permissionsOf(probe);
        std::error_code error;
        std::filesystem::remove(probe, error);
        return permissions;
    }

    /// Whether this process is stopped by permissions: not as root, nor on a file system that ignores them.
    bool permissionsApply(const std::filesystem::path& unreadableFile)
    {
        return !std::ifstream(unreadableFile).is_open();
    }

}

// ── readFile() and writeFile() ──────────────────────────────────────────────────────────────────

TEST(SystemFileTests, RoundTripsTextByteForByte)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "text.txt";

    for (const std::string& content : {std::string("hello"), std::string("a\0b", 3), std::string("line\r\nnext\n"), std::string("\xC3\xA9 \xFF")}) {
        ASSERT_TRUE(System::writeFile(path, content));
        EXPECT_EQ(System::readFile(path), content);
    }
}

TEST(SystemFileTests, RoundTripsAMebibyteOfRandomBytes)
{
    constexpr std::size_t kMebibyte = std::size_t{1024} * 1024;
    constexpr unsigned kSeed = 42;

    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "random.bin";

    std::mt19937 engine(kSeed);
    std::string content(kMebibyte, '\0');
    std::ranges::generate(content, [&engine] { return static_cast<char>(engine()); });

    ASSERT_TRUE(System::writeFile(path, content));
    EXPECT_EQ(System::readFile(path), content);
}

TEST(SystemFileTests, RoundTripsBytes)
{
    constexpr std::size_t kByteValues = 256;

    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "bytes.bin";

    std::vector<std::byte> content(kByteValues);
    for (std::size_t i = 0; i < content.size(); ++i)
        content[i] = static_cast<std::byte>(i);

    ASSERT_TRUE(System::writeFile(path, content));
    EXPECT_EQ(System::readFileBytes(path), content);
}

TEST(SystemFileTests, ReadsAnEmptyFile)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "empty.txt";

    ASSERT_TRUE(System::writeFile(path, ""));
    EXPECT_TRUE(std::filesystem::is_regular_file(path));
    EXPECT_EQ(System::readFile(path), "");
    EXPECT_EQ(System::readFileBytes(path), std::vector<std::byte>());
}

TEST(SystemFileTests, ReadsAFileWhoseSizeIsUnknown)
{
    std::error_code error;
    EXPECT_EQ(std::filesystem::file_size("/proc/self/status", error), 0U);   // what the system reports

    const auto status = System::readFile("/proc/self/status");
    ASSERT_TRUE(status) << status.error().message();
    EXPECT_TRUE(status->starts_with("Name:"));
    EXPECT_TRUE(status->ends_with('\n'));
}

TEST(SystemFileTests, ReadsAFileOfUnknownSizeLargerThanOneRead)
{
    constexpr std::size_t kOneRead = 4096;

    const auto mappings = System::readFile("/proc/self/smaps");
    ASSERT_TRUE(mappings) << mappings.error().message();
    EXPECT_GT(mappings->size(), kOneRead);
    EXPECT_TRUE(mappings->ends_with('\n'));
}

TEST(SystemFileTests, ReadsAFileUpToItsLimit)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "ten.txt";
    ASSERT_TRUE(System::writeFile(path, "0123456789"));

    EXPECT_EQ(System::readFile(path, 10), "0123456789");
    EXPECT_EQ(errorOf(System::readFile(path, 9)), std::errc::file_too_large);
    EXPECT_EQ(errorOf(System::readFileBytes(path, 9)), std::errc::file_too_large);
    EXPECT_EQ(errorOf(System::readFile(path, 0)), std::errc::file_too_large);

    const std::filesystem::path empty = folder->path() / "empty.txt";
    ASSERT_TRUE(System::writeFile(empty, ""));
    EXPECT_EQ(System::readFile(empty, 0), "");
}

TEST(SystemFileTests, StopsAFileOfUnknownSizeAtItsLimit)
{
    constexpr std::size_t kMebibyte = std::size_t{1024} * 1024;
    constexpr std::size_t kSmall = 16;

    EXPECT_EQ(errorOf(System::readFile("/dev/zero", kMebibyte)), std::errc::file_too_large);   // it never ends
    EXPECT_EQ(errorOf(System::readFileBytes("/proc/self/status", kSmall)), std::errc::file_too_large);
}

TEST(SystemFileTests, ReplacesTheWholeContent)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "text.txt";

    ASSERT_TRUE(System::writeFile(path, "a longer first content"));
    ASSERT_TRUE(System::writeFile(path, "short"));
    EXPECT_EQ(System::readFile(path), "short");
}

TEST(SystemFileTests, CreatesAFileWithTheUsualPermissions)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "new.txt";

    ASSERT_TRUE(System::writeFile(path, "text"));
    EXPECT_EQ(permissionsOf(path), usualPermissions(folder->path()));
}

TEST(SystemFileTests, CreatesAFileWithTheGivenPermissions)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const Perms secret = Perms::owner_read | Perms::owner_write;   // 0600, untouched by the usual umask

    ASSERT_TRUE(System::writeFile(folder->path() / "written", "secret", secret));
    ASSERT_TRUE(System::appendFile(folder->path() / "appended", "secret", secret));
    ASSERT_TRUE(System::createFile(folder->path() / "created", "secret", secret));
    ASSERT_TRUE(System::writeFileAtomic(folder->path() / "atomic", "secret", secret));
    for (const std::string& name : namesIn(folder->path()))
        EXPECT_EQ(permissionsOf(folder->path() / name), secret) << name;
}

TEST(SystemFileTests, LeavesThePermissionsOfAnExistingFile)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "shared.txt";
    const Perms permissions = Perms::owner_read | Perms::owner_write | Perms::group_read;   // 0640

    ASSERT_TRUE(System::writeFile(path, "old"));
    std::error_code error;
    std::filesystem::permissions(path, permissions, error);
    ASSERT_FALSE(error) << error.message();

    ASSERT_TRUE(System::writeFile(path, "new", Perms::owner_read | Perms::owner_write));
    ASSERT_TRUE(System::appendFile(path, "!", Perms::owner_read | Perms::owner_write));
    EXPECT_EQ(permissionsOf(path), permissions);
    EXPECT_EQ(System::readFile(path), "new!");
}

TEST(SystemFileTests, ReportsAMissingFile)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "missing.txt";

    EXPECT_EQ(errorOf(System::readFile(path)), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(System::readFileBytes(path)), std::errc::no_such_file_or_directory);
}

TEST(SystemFileTests, ReportsADirectory)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();

    EXPECT_EQ(errorOf(System::readFile(folder->path())), std::errc::is_a_directory);
    EXPECT_EQ(errorOf(System::readFileBytes(folder->path())), std::errc::is_a_directory);
    EXPECT_EQ(errorOf(System::writeFile(folder->path(), "text")), std::errc::is_a_directory);
    EXPECT_EQ(errorOf(System::appendFile(folder->path(), "text")), std::errc::is_a_directory);
}

TEST(SystemFileTests, ReportsAFileItMayNotRead)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "secret.txt";
    ASSERT_TRUE(System::writeFile(path, "secret"));

    std::error_code error;
    std::filesystem::permissions(path, Perms::none, error);
    ASSERT_FALSE(error) << error.message();
    if (!permissionsApply(path))
        GTEST_SKIP() << "permissions are not enforced here (root, or a file system without them)";

    EXPECT_EQ(errorOf(System::readFile(path)), std::errc::permission_denied);
    EXPECT_EQ(errorOf(System::writeFile(path, "text")), std::errc::permission_denied);
}

TEST(SystemFileTests, NeverCreatesTheFolder)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "missing" / "text.txt";

    EXPECT_EQ(errorOf(System::writeFile(path, "text")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(System::appendFile(path, "text")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(System::createFile(path, "text")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(System::writeFileAtomic(path, "text")), std::errc::no_such_file_or_directory);
    EXPECT_TRUE(namesIn(folder->path()).empty());
}

// ── appendFile() ────────────────────────────────────────────────────────────────────────────────

TEST(SystemFileTests, AppendsToTheEndAndCreatesAMissingFile)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "log.txt";

    ASSERT_TRUE(System::appendFile(path, "first\n"));
    ASSERT_TRUE(System::appendFile(path, "second\n"));
    ASSERT_TRUE(System::appendFile(path, ""));
    EXPECT_EQ(System::readFile(path), "first\nsecond\n");
}

TEST(SystemFileTests, AppendsBytes)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "records.bin";
    const std::vector<std::byte> record = {std::byte{0}, std::byte{0xFF}};

    ASSERT_TRUE(System::appendFile(path, record));
    ASSERT_TRUE(System::appendFile(path, record));
    EXPECT_EQ(System::readFileBytes(path), (std::vector<std::byte>{std::byte{0}, std::byte{0xFF}, std::byte{0}, std::byte{0xFF}}));
}

// ── createFile() ────────────────────────────────────────────────────────────────────────────────

TEST(SystemFileTests, CreatesANewFile)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "data.bin";
    const std::vector<std::byte> content = {std::byte{0xCA}, std::byte{0xFE}};

    ASSERT_TRUE(System::createFile(path, content));
    EXPECT_EQ(System::readFileBytes(path), content);
}

TEST(SystemFileTests, NeverReplacesAnExistingFile)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "app.lock";

    ASSERT_TRUE(System::createFile(path, "first"));
    EXPECT_EQ(errorOf(System::createFile(path, "second")), std::errc::file_exists);
    EXPECT_EQ(System::readFile(path), "first");

    EXPECT_EQ(errorOf(System::createFile(folder->path(), "text")), std::errc::file_exists);   // a directory too
}

// ── writeFileAtomic() ───────────────────────────────────────────────────────────────────────────

TEST(SystemFileTests, WritesANewFileAtomically)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "settings.json";

    ASSERT_TRUE(System::writeFileAtomic(path, R"({"volume": 80})"));
    EXPECT_EQ(System::readFile(path), R"({"volume": 80})");
    EXPECT_EQ(namesIn(folder->path()), (Names{"settings.json"}));   // no temporary left
}

TEST(SystemFileTests, ReplacesAnExistingFileAtomically)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "settings.json";

    ASSERT_TRUE(System::writeFile(path, "old content, longer than the new one"));
    ASSERT_TRUE(System::writeFileAtomic(path, "new"));
    EXPECT_EQ(System::readFile(path), "new");
    EXPECT_EQ(namesIn(folder->path()), (Names{"settings.json"}));
}

TEST(SystemFileTests, WritesBytesAtomically)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "save.bin";
    const std::vector<std::byte> content = {std::byte{0}, std::byte{0xCA}, std::byte{0xFE}};

    ASSERT_TRUE(System::writeFileAtomic(path, content));
    EXPECT_EQ(System::readFileBytes(path), content);
}

TEST(SystemFileTests, KeepsThePermissionsOfTheFileItReplaces)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "settings.json";
    const Perms permissions = Perms::owner_read | Perms::owner_write | Perms::group_read;   // 0640

    ASSERT_TRUE(System::writeFile(path, "old"));
    std::error_code error;
    std::filesystem::permissions(path, permissions, error);
    ASSERT_FALSE(error) << error.message();

    ASSERT_TRUE(System::writeFileAtomic(path, "new"));
    EXPECT_EQ(permissionsOf(path), permissions);
}

TEST(SystemFileTests, GivesANewFileTheUsualPermissionsAtomically)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "settings.json";

    ASSERT_TRUE(System::writeFileAtomic(path, "new"));
    EXPECT_EQ(permissionsOf(path), usualPermissions(folder->path()));
}

TEST(SystemFileTests, LeavesTheOldFileIntactAfterAFailure)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "settings.json";
    ASSERT_TRUE(System::writeFile(path, "old"));

    std::error_code error;
    std::filesystem::permissions(folder->path(), Perms::owner_read | Perms::owner_exec, error);   // no new file allowed
    ASSERT_FALSE(error) << error.message();
    const bool enforced = !std::ofstream(folder->path() / "probe").is_open();

    const auto written = System::writeFileAtomic(path, "new");
    std::filesystem::remove(folder->path() / "probe", error);
    std::filesystem::permissions(folder->path(), Perms::owner_all, error);   // so that the folder can be removed
    if (!enforced)
        GTEST_SKIP() << "permissions are not enforced here (root, or a file system without them)";

    EXPECT_EQ(errorOf(written), std::errc::permission_denied);
    EXPECT_EQ(System::readFile(path), "old");
    EXPECT_EQ(namesIn(folder->path()), (Names{"settings.json"}));
}

TEST(SystemFileTests, ReplacesASymbolicLinkNotItsTarget)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path target = folder->path() / "target.txt";
    const std::filesystem::path link = folder->path() / "link.txt";
    ASSERT_TRUE(System::writeFile(target, "target"));

    std::error_code error;
    std::filesystem::create_symlink(target, link, error);
    ASSERT_FALSE(error) << error.message();

    ASSERT_TRUE(System::writeFileAtomic(link, "new"));
    EXPECT_FALSE(std::filesystem::is_symlink(link));
    EXPECT_EQ(System::readFile(link), "new");
    EXPECT_EQ(System::readFile(target), "target");
}

TEST(SystemFileTests, RefusesToReplaceADirectoryAtomically)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "sub";

    std::error_code error;
    ASSERT_TRUE(std::filesystem::create_directory(path, error)) << error.message();
    EXPECT_EQ(errorOf(System::writeFileAtomic(path, "text")), std::errc::is_a_directory);
    EXPECT_EQ(namesIn(folder->path()), (Names{"sub"}));
}

TEST(SystemFileTests, WritesAtomicallyARelativePath)
{
    const auto folder = System::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();

    std::error_code error;
    const std::filesystem::path previous = std::filesystem::current_path(error);
    std::filesystem::current_path(folder->path(), error);
    ASSERT_FALSE(error) << error.message();
    const auto written = System::writeFileAtomic("relative.txt", "text");   // in the current folder
    std::filesystem::current_path(previous, error);

    EXPECT_TRUE(written);
    EXPECT_EQ(System::readFile(folder->path() / "relative.txt"), "text");
    EXPECT_EQ(namesIn(folder->path()), (Names{"relative.txt"}));
}
