#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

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

#if defined(__linux__)
#include <signal.h>   // NOLINT(modernize-deprecated-headers): SIGXFSZ is POSIX, in <signal.h> only
#include <sys/resource.h>
#endif

namespace Fs = NVLib::FileSystem;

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

#if defined(__linux__)
    /// Limits the size of the files this process writes, for its scope: a write beyond fails with `file_too_large`, the
    /// way a full disk makes a write fail.
    class FileSizeLimit final {
    public:
        explicit FileSizeLimit(rlim_t bytes) : _previousHandler(::signal(SIGXFSZ, SIG_IGN))   // the write fails instead of ending the process
        {
            ::getrlimit(RLIMIT_FSIZE, &_previous);
            rlimit limit = _previous;
            limit.rlim_cur = bytes;
            ::setrlimit(RLIMIT_FSIZE, &limit);
        }

        ~FileSizeLimit()
        {
            ::setrlimit(RLIMIT_FSIZE, &_previous);
            ::signal(SIGXFSZ, _previousHandler);
        }

        FileSizeLimit(const FileSizeLimit&) = delete;
        FileSizeLimit& operator=(const FileSizeLimit&) = delete;
        FileSizeLimit(FileSizeLimit&&) = delete;
        FileSizeLimit& operator=(FileSizeLimit&&) = delete;

    private:
        void (*_previousHandler)(int);
        rlimit _previous{};
    };
#endif

}

// ── readFile() and writeFile() ──────────────────────────────────────────────────────────────────

TEST(FileSystemFileTests, RoundTripsTextByteForByte)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "text.txt";

    for (const std::string& content : {std::string("hello"), std::string("a\0b", 3), std::string("line\r\nnext\n"), std::string("\xC3\xA9 \xFF")}) {
        ASSERT_TRUE(Fs::writeFile(path, content));
        EXPECT_EQ(Fs::readFile(path), content);
    }
}

TEST(FileSystemFileTests, RoundTripsAMebibyteOfRandomBytes)
{
    constexpr std::size_t kMebibyte = std::size_t{1024} * 1024;
    constexpr unsigned kSeed = 42;

    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "random.bin";

    std::mt19937 engine(kSeed);
    std::string content(kMebibyte, '\0');
    std::ranges::generate(content, [&engine] { return static_cast<char>(engine()); });

    ASSERT_TRUE(Fs::writeFile(path, content));
    EXPECT_EQ(Fs::readFile(path), content);
}

TEST(FileSystemFileTests, RoundTripsBytes)
{
    constexpr std::size_t kByteValues = 256;

    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "bytes.bin";

    std::vector<std::byte> content(kByteValues);
    for (std::size_t i = 0; i < content.size(); ++i)
        content[i] = static_cast<std::byte>(i);

    ASSERT_TRUE(Fs::writeFile(path, content));
    EXPECT_EQ(Fs::readFileBytes(path), content);
}

TEST(FileSystemFileTests, ReadsAnEmptyFile)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "empty.txt";

    ASSERT_TRUE(Fs::writeFile(path, ""));
    EXPECT_TRUE(std::filesystem::is_regular_file(path));
    EXPECT_EQ(Fs::readFile(path), "");
    EXPECT_EQ(Fs::readFileBytes(path), std::vector<std::byte>());
}

TEST(FileSystemFileTests, ReadsAFileWhoseSizeIsUnknown)
{
    std::error_code error;
    EXPECT_EQ(std::filesystem::file_size("/proc/self/status", error), 0U);   // what the system reports

    const auto status = Fs::readFile("/proc/self/status");
    ASSERT_TRUE(status) << status.error().message();
    EXPECT_TRUE(status->starts_with("Name:"));
    EXPECT_TRUE(status->ends_with('\n'));
}

TEST(FileSystemFileTests, ReadsAFileOfUnknownSizeLargerThanOneRead)
{
    constexpr std::size_t kOneRead = 4096;

    const auto mappings = Fs::readFile("/proc/self/smaps");
    ASSERT_TRUE(mappings) << mappings.error().message();
    EXPECT_GT(mappings->size(), kOneRead);
    EXPECT_TRUE(mappings->ends_with('\n'));
}

TEST(FileSystemFileTests, ReadsAFileUpToItsLimit)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "ten.txt";
    ASSERT_TRUE(Fs::writeFile(path, "0123456789"));

    EXPECT_EQ(Fs::readFile(path, 10), "0123456789");
    EXPECT_EQ(errorOf(Fs::readFile(path, 9)), std::errc::file_too_large);
    EXPECT_EQ(errorOf(Fs::readFileBytes(path, 9)), std::errc::file_too_large);
    EXPECT_EQ(errorOf(Fs::readFile(path, 0)), std::errc::file_too_large);

    const std::filesystem::path empty = folder->path() / "empty.txt";
    ASSERT_TRUE(Fs::writeFile(empty, ""));
    EXPECT_EQ(Fs::readFile(empty, 0), "");
}

TEST(FileSystemFileTests, StopsAFileOfUnknownSizeAtItsLimit)
{
    constexpr std::size_t kMebibyte = std::size_t{1024} * 1024;
    constexpr std::size_t kSmall = 16;

    EXPECT_EQ(errorOf(Fs::readFile("/dev/zero", kMebibyte)), std::errc::file_too_large);   // it never ends
    EXPECT_EQ(errorOf(Fs::readFileBytes("/proc/self/status", kSmall)), std::errc::file_too_large);
}

TEST(FileSystemFileTests, ReplacesTheWholeContent)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "text.txt";

    ASSERT_TRUE(Fs::writeFile(path, "a longer first content"));
    ASSERT_TRUE(Fs::writeFile(path, "short"));
    EXPECT_EQ(Fs::readFile(path), "short");
}

TEST(FileSystemFileTests, CreatesAFileWithTheUsualPermissions)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "new.txt";

    ASSERT_TRUE(Fs::writeFile(path, "text"));
    EXPECT_EQ(permissionsOf(path), usualPermissions(folder->path()));
}

TEST(FileSystemFileTests, CreatesAFileWithTheGivenPermissions)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const Perms secret = Perms::owner_read | Perms::owner_write;   // 0600, untouched by the usual umask

    ASSERT_TRUE(Fs::writeFile(folder->path() / "written", "secret", secret));
    ASSERT_TRUE(Fs::appendFile(folder->path() / "appended", "secret", secret));
    ASSERT_TRUE(Fs::createFile(folder->path() / "created", "secret", secret));
    ASSERT_TRUE(Fs::writeFileAtomic(folder->path() / "atomic", "secret", secret));
    for (const std::string& name : namesIn(folder->path()))
        EXPECT_EQ(permissionsOf(folder->path() / name), secret) << name;
}

TEST(FileSystemFileTests, LeavesThePermissionsOfAnExistingFile)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "shared.txt";
    const Perms permissions = Perms::owner_read | Perms::owner_write | Perms::group_read;   // 0640

    ASSERT_TRUE(Fs::writeFile(path, "old"));
    std::error_code error;
    std::filesystem::permissions(path, permissions, error);
    ASSERT_FALSE(error) << error.message();

    ASSERT_TRUE(Fs::writeFile(path, "new", Perms::owner_read | Perms::owner_write));
    ASSERT_TRUE(Fs::appendFile(path, "!", Perms::owner_read | Perms::owner_write));
    EXPECT_EQ(permissionsOf(path), permissions);
    EXPECT_EQ(Fs::readFile(path), "new!");
}

TEST(FileSystemFileTests, ReportsAMissingFile)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "missing.txt";

    EXPECT_EQ(errorOf(Fs::readFile(path)), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(Fs::readFileBytes(path)), std::errc::no_such_file_or_directory);
}

TEST(FileSystemFileTests, ReportsADirectory)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();

    EXPECT_EQ(errorOf(Fs::readFile(folder->path())), std::errc::is_a_directory);
    EXPECT_EQ(errorOf(Fs::readFileBytes(folder->path())), std::errc::is_a_directory);
    EXPECT_EQ(errorOf(Fs::writeFile(folder->path(), "text")), std::errc::is_a_directory);
    EXPECT_EQ(errorOf(Fs::appendFile(folder->path(), "text")), std::errc::is_a_directory);
}

TEST(FileSystemFileTests, ReportsAFileItMayNotRead)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "secret.txt";
    ASSERT_TRUE(Fs::writeFile(path, "secret"));

    std::error_code error;
    std::filesystem::permissions(path, Perms::none, error);
    ASSERT_FALSE(error) << error.message();
    if (!permissionsApply(path))
        GTEST_SKIP() << "permissions are not enforced here (root, or a file system without them)";

    EXPECT_EQ(errorOf(Fs::readFile(path)), std::errc::permission_denied);
    EXPECT_EQ(errorOf(Fs::writeFile(path, "text")), std::errc::permission_denied);
}

TEST(FileSystemFileTests, NeverCreatesTheFolder)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "missing" / "text.txt";

    EXPECT_EQ(errorOf(Fs::writeFile(path, "text")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(Fs::appendFile(path, "text")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(Fs::createFile(path, "text")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(Fs::writeFileAtomic(path, "text")), std::errc::no_such_file_or_directory);
    EXPECT_TRUE(namesIn(folder->path()).empty());
}

// ── appendFile() ────────────────────────────────────────────────────────────────────────────────

TEST(FileSystemFileTests, AppendsToTheEndAndCreatesAMissingFile)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "log.txt";

    ASSERT_TRUE(Fs::appendFile(path, "first\n"));
    ASSERT_TRUE(Fs::appendFile(path, "second\n"));
    ASSERT_TRUE(Fs::appendFile(path, ""));
    EXPECT_EQ(Fs::readFile(path), "first\nsecond\n");
}

TEST(FileSystemFileTests, AppendsBytes)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "records.bin";
    const std::vector<std::byte> record = {std::byte{0}, std::byte{0xFF}};

    ASSERT_TRUE(Fs::appendFile(path, record));
    ASSERT_TRUE(Fs::appendFile(path, record));
    EXPECT_EQ(Fs::readFileBytes(path), (std::vector<std::byte>{std::byte{0}, std::byte{0xFF}, std::byte{0}, std::byte{0xFF}}));
}

// ── createFile() ────────────────────────────────────────────────────────────────────────────────

TEST(FileSystemFileTests, CreatesANewFile)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "data.bin";
    const std::vector<std::byte> content = {std::byte{0xCA}, std::byte{0xFE}};

    ASSERT_TRUE(Fs::createFile(path, content));
    EXPECT_EQ(Fs::readFileBytes(path), content);
}

TEST(FileSystemFileTests, NeverReplacesAnExistingFile)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "app.lock";

    ASSERT_TRUE(Fs::createFile(path, "first"));
    EXPECT_EQ(errorOf(Fs::createFile(path, "second")), std::errc::file_exists);
    EXPECT_EQ(Fs::readFile(path), "first");

    EXPECT_EQ(errorOf(Fs::createFile(folder->path(), "text")), std::errc::file_exists);   // a directory too
}

#if defined(__linux__)
TEST(FileSystemFileTests, RemovesTheFileItCreatedWhenTheWriteFails)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "data.bin";

    std::expected<void, std::error_code> created;
    {
        const FileSizeLimit limit(4);
        created = Fs::createFile(path, "longer than four bytes");
    }
    EXPECT_EQ(errorOf(created), std::errc::file_too_large);
    EXPECT_TRUE(namesIn(folder->path()).empty());
}
#endif

// ── writeFileAtomic() ───────────────────────────────────────────────────────────────────────────

TEST(FileSystemFileTests, WritesANewFileAtomically)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "settings.json";

    ASSERT_TRUE(Fs::writeFileAtomic(path, R"({"volume": 80})"));
    EXPECT_EQ(Fs::readFile(path), R"({"volume": 80})");
    EXPECT_EQ(namesIn(folder->path()), (Names{"settings.json"}));   // no temporary left
}

TEST(FileSystemFileTests, ReplacesAnExistingFileAtomically)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "settings.json";

    ASSERT_TRUE(Fs::writeFile(path, "old content, longer than the new one"));
    ASSERT_TRUE(Fs::writeFileAtomic(path, "new"));
    EXPECT_EQ(Fs::readFile(path), "new");
    EXPECT_EQ(namesIn(folder->path()), (Names{"settings.json"}));
}

TEST(FileSystemFileTests, WritesBytesAtomically)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "save.bin";
    const std::vector<std::byte> content = {std::byte{0}, std::byte{0xCA}, std::byte{0xFE}};

    ASSERT_TRUE(Fs::writeFileAtomic(path, content));
    EXPECT_EQ(Fs::readFileBytes(path), content);
}

TEST(FileSystemFileTests, KeepsThePermissionsOfTheFileItReplaces)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "settings.json";
    const Perms permissions = Perms::owner_read | Perms::owner_write | Perms::group_read;   // 0640

    ASSERT_TRUE(Fs::writeFile(path, "old"));
    std::error_code error;
    std::filesystem::permissions(path, permissions, error);
    ASSERT_FALSE(error) << error.message();

    ASSERT_TRUE(Fs::writeFileAtomic(path, "new"));
    EXPECT_EQ(permissionsOf(path), permissions);
}

TEST(FileSystemFileTests, GivesANewFileTheUsualPermissionsAtomically)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "settings.json";

    ASSERT_TRUE(Fs::writeFileAtomic(path, "new"));
    EXPECT_EQ(permissionsOf(path), usualPermissions(folder->path()));
}

TEST(FileSystemFileTests, LeavesTheOldFileIntactAfterAFailure)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "settings.json";
    ASSERT_TRUE(Fs::writeFile(path, "old"));

    std::error_code error;
    std::filesystem::permissions(folder->path(), Perms::owner_read | Perms::owner_exec, error);   // no new file allowed
    ASSERT_FALSE(error) << error.message();
    const bool enforced = !std::ofstream(folder->path() / "probe").is_open();

    const auto written = Fs::writeFileAtomic(path, "new");
    std::filesystem::remove(folder->path() / "probe", error);
    std::filesystem::permissions(folder->path(), Perms::owner_all, error);   // so that the folder can be removed
    if (!enforced)
        GTEST_SKIP() << "permissions are not enforced here (root, or a file system without them)";

    EXPECT_EQ(errorOf(written), std::errc::permission_denied);
    EXPECT_EQ(Fs::readFile(path), "old");
    EXPECT_EQ(namesIn(folder->path()), (Names{"settings.json"}));
}

TEST(FileSystemFileTests, ReplacesASymbolicLinkNotItsTarget)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path target = folder->path() / "target.txt";
    const std::filesystem::path link = folder->path() / "link.txt";
    ASSERT_TRUE(Fs::writeFile(target, "target"));

    std::error_code error;
    std::filesystem::create_symlink(target, link, error);
    ASSERT_FALSE(error) << error.message();

    ASSERT_TRUE(Fs::writeFileAtomic(link, "new"));
    EXPECT_FALSE(std::filesystem::is_symlink(link));
    EXPECT_EQ(Fs::readFile(link), "new");
    EXPECT_EQ(Fs::readFile(target), "target");
}

TEST(FileSystemFileTests, RefusesToReplaceADirectoryAtomically)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "sub";

    std::error_code error;
    ASSERT_TRUE(std::filesystem::create_directory(path, error)) << error.message();
    EXPECT_EQ(errorOf(Fs::writeFileAtomic(path, "text")), std::errc::is_a_directory);
    EXPECT_EQ(namesIn(folder->path()), (Names{"sub"}));
}

TEST(FileSystemFileTests, WritesAtomicallyARelativePath)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();

    std::error_code error;
    const std::filesystem::path previous = std::filesystem::current_path(error);
    std::filesystem::current_path(folder->path(), error);
    ASSERT_FALSE(error) << error.message();
    const auto written = Fs::writeFileAtomic("relative.txt", "text");   // in the current folder
    std::filesystem::current_path(previous, error);

    EXPECT_TRUE(written);
    EXPECT_EQ(Fs::readFile(folder->path() / "relative.txt"), "text");
    EXPECT_EQ(namesIn(folder->path()), (Names{"relative.txt"}));
}

#if defined(__linux__)
TEST(FileSystemFileTests, LeavesNoTemporaryWhenTheAtomicWriteFails)
{
    const auto folder = Fs::TemporaryDirectory::create();
    ASSERT_TRUE(folder) << folder.error().message();
    const std::filesystem::path path = folder->path() / "settings.json";
    ASSERT_TRUE(Fs::writeFile(path, "old"));

    std::expected<void, std::error_code> written;
    {
        const FileSizeLimit limit(4);
        written = Fs::writeFileAtomic(path, "longer than four bytes");
    }
    EXPECT_EQ(errorOf(written), std::errc::file_too_large);
    EXPECT_EQ(Fs::readFile(path), "old");
    EXPECT_EQ(namesIn(folder->path()), (Names{"settings.json"}));
}
#endif
