#include <NVLib/FileSystem/MappedFile.hpp>
#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace Fs = NVLib::FileSystem;

namespace {

    /// The error of `result`, or no error when it holds a value.
    template <typename T>
    std::error_code errorOf(const std::expected<T, std::error_code>& result)
    {
        return result ? std::error_code() : result.error();
    }

    /// Whether this process is stopped by permissions: not as root, nor on a file system that ignores them.
    bool permissionsApply(const std::filesystem::path& unreadableFile)
    {
        return !std::ifstream(unreadableFile).is_open();
    }

}

// ── open() ──────────────────────────────────────────────────────────────────────────────────────

TEST(FileSystemMappedFileTests, MapsTheContentOfAFile)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "words.txt";
    ASSERT_TRUE(Fs::writeFile(path, "apple\nbanana\n"));

    const auto mapped = Fs::MappedFile::open(path);
    ASSERT_TRUE(mapped) << mapped.error().message();
    EXPECT_EQ(mapped->text(), "apple\nbanana\n");
    EXPECT_EQ(mapped->size(), std::string_view("apple\nbanana\n").size());
    EXPECT_EQ(mapped->bytes().size(), mapped->size());
    EXPECT_FALSE(mapped->empty());
}

TEST(FileSystemMappedFileTests, MapsTheBytesAsTheyAre)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "data.bin";
    const std::vector<std::byte> content = {std::byte{0}, std::byte{0x0A}, std::byte{0xFF}, std::byte{0}};
    ASSERT_TRUE(Fs::writeFile(path, content));

    const auto mapped = Fs::MappedFile::open(path);
    ASSERT_TRUE(mapped) << mapped.error().message();
    EXPECT_TRUE(std::ranges::equal(mapped->bytes(), content));
    EXPECT_EQ(mapped->text(), std::string_view("\0\n\xFF\0", 4));
}

TEST(FileSystemMappedFileTests, MapsALargeFileWhoseSizeIsNotAPageMultiple)
{
    constexpr std::size_t kSize = (std::size_t{4} * 1024 * 1024) + 7;   // 4 MiB and 7 bytes: the last page is partial

    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "large.bin";
    std::string content(kSize, 'x');
    content.back() = '!';
    ASSERT_TRUE(Fs::writeFile(path, content));

    const auto mapped = Fs::MappedFile::open(path);
    ASSERT_TRUE(mapped) << mapped.error().message();
    EXPECT_EQ(mapped->size(), kSize);
    EXPECT_EQ(mapped->text(), content);
    EXPECT_EQ(mapped->text().back(), '!');
}

TEST(FileSystemMappedFileTests, MapsAnEmptyFile)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "empty.txt";
    ASSERT_TRUE(Fs::writeFile(path, ""));

    const auto mapped = Fs::MappedFile::open(path);
    ASSERT_TRUE(mapped) << mapped.error().message();
    EXPECT_TRUE(mapped->empty());
    EXPECT_EQ(mapped->size(), 0U);
    EXPECT_EQ(mapped->text(), "");
    EXPECT_TRUE(mapped->bytes().empty());
}

TEST(FileSystemMappedFileTests, MapsAFileOfUnknownSizeAsEmpty)
{
    const auto mapped = Fs::MappedFile::open("/proc/self/status");   // its size is reported as 0
    ASSERT_TRUE(mapped) << mapped.error().message();
    EXPECT_TRUE(mapped->empty());
}

TEST(FileSystemMappedFileTests, KeepsTheMappingAfterTheFileIsRemoved)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "gone.txt";
    ASSERT_TRUE(Fs::writeFile(path, "still here"));

    const auto mapped = Fs::MappedFile::open(path);
    ASSERT_TRUE(mapped) << mapped.error().message();
    std::error_code error;
    ASSERT_TRUE(std::filesystem::remove(path, error)) << error.message();
    EXPECT_EQ(mapped->text(), "still here");
}

TEST(FileSystemMappedFileTests, ReportsAMissingFile)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    EXPECT_EQ(errorOf(Fs::MappedFile::open(folder->path() / "missing.txt")), std::errc::no_such_file_or_directory);
}

TEST(FileSystemMappedFileTests, ReportsADirectory)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    EXPECT_EQ(errorOf(Fs::MappedFile::open(folder->path())), std::errc::is_a_directory);
}

TEST(FileSystemMappedFileTests, ReportsAFileItMayNotRead)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "secret.txt";
    ASSERT_TRUE(Fs::writeFile(path, "secret"));

    std::error_code error;
    std::filesystem::permissions(path, std::filesystem::perms::none, error);
    ASSERT_FALSE(error) << error.message();
    if (!permissionsApply(path))
        GTEST_SKIP() << "permissions are not enforced here (root, or a file system without them)";

    EXPECT_EQ(errorOf(Fs::MappedFile::open(path)), std::errc::permission_denied);
}

// ── Moves ───────────────────────────────────────────────────────────────────────────────────────

TEST(FileSystemMappedFileTests, AMoveKeepsTheViewsValidAndEmptiesTheSource)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "moved.txt";
    ASSERT_TRUE(Fs::writeFile(path, "content"));

    auto source = Fs::MappedFile::open(path);
    ASSERT_TRUE(source) << source.error().message();
    const std::string_view view = source->text();

    const Fs::MappedFile target = std::move(*source);
    EXPECT_EQ(target.text(), "content");
    EXPECT_EQ(view, "content");   // the same mapping: a view taken before the move stays valid
    EXPECT_TRUE(source->empty());   // NOLINT(bugprone-use-after-move): the moved-from state is what is tested
    EXPECT_EQ(source->text(), "");   // NOLINT(bugprone-use-after-move): the moved-from state is what is tested
}

TEST(FileSystemMappedFileTests, AMoveAssignmentUnmapsTheFileItMapped)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    ASSERT_TRUE(Fs::writeFile(folder->path() / "first.txt", "first"));
    ASSERT_TRUE(Fs::writeFile(folder->path() / "second.txt", "second"));

    auto first = Fs::MappedFile::open(folder->path() / "first.txt");
    auto second = Fs::MappedFile::open(folder->path() / "second.txt");
    ASSERT_TRUE(first && second);

    *first = std::move(*second);
    EXPECT_EQ(first->text(), "second");
    EXPECT_TRUE(second->empty());   // NOLINT(bugprone-use-after-move): the moved-from state is what is tested
}
