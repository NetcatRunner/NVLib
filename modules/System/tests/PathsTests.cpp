#include <NVLib/System/Paths.hpp>

#include <gtest/gtest.h>

#include <expected>
#include <filesystem>
#include <system_error>

#if defined(__linux__)
#include <NVLib/System/Environment.hpp>

#include <array>
#include <cstdlib>
#include <fstream>
#include <map>
#include <optional>
#include <string>
#include <string_view>

#include <pwd.h>
#include <sched.h>
#include <stdlib.h>   // NOLINT(modernize-deprecated-headers): mkdtemp() is POSIX, in <stdlib.h> only
#include <unistd.h>
#endif

namespace System = NVLib::System;

namespace {

    /// The error of `result`, or no error.
    template <typename T>
    std::error_code errorOf(const std::expected<T, std::error_code>& result)
    {
        return result ? std::error_code() : result.error();
    }

}

// ── executablePath() and executableDirectory() ──────────────────────────────────────────────────

TEST(SystemPathsTests, GivesTheCanonicalPathOfTheProgram)
{
    const auto path = System::executablePath();
    ASSERT_TRUE(path) << path.error().message();

    EXPECT_TRUE(path->is_absolute());
    EXPECT_TRUE(std::filesystem::is_regular_file(*path));
    EXPECT_EQ(path->stem(), "NVLibSystemTests");
    EXPECT_EQ(std::filesystem::canonical(*path), *path);
}

TEST(SystemPathsTests, GivesTheFolderOfTheProgram)
{
    const auto path = System::executablePath();
    const auto folder = System::executableDirectory();
    ASSERT_TRUE(path && folder);

    EXPECT_EQ(*folder, path->parent_path());
    EXPECT_EQ(folder->filename(), "bin");
}

TEST(SystemPathsTests, DoesNotDependOnTheCurrentFolder)
{
    const auto before = System::executablePath();
    const std::filesystem::path current = std::filesystem::current_path();
    std::filesystem::current_path(current.root_path());
    const auto after = System::executablePath();
    std::filesystem::current_path(current);

    ASSERT_TRUE(before && after);
    EXPECT_EQ(*before, *after);
}

// ── The program started another way ──────────────────────────────────────────────────────────────

#if defined(__linux__)

namespace {

    constexpr int kRefused = 2;

    /// A new folder, removed at the end of its scope.
    class ScratchFolder final {
    public:
        ScratchFolder()
        {
            std::string name = (std::filesystem::canonical(std::filesystem::temp_directory_path()) / "nvlib-paths-XXXXXX").string();
            EXPECT_NE(::mkdtemp(name.data()), nullptr);
            _path = name;
        }

        ~ScratchFolder()
        {
            std::error_code ignored;
            std::filesystem::remove_all(_path, ignored);
        }

        ScratchFolder(const ScratchFolder&) = delete;
        ScratchFolder(ScratchFolder&&) = delete;
        ScratchFolder& operator=(const ScratchFolder&) = delete;
        ScratchFolder& operator=(ScratchFolder&&) = delete;

        [[nodiscard]] const std::filesystem::path& path() const noexcept { return _path; }

    private:
        std::filesystem::path _path;
    };

    /// What start() writes when its test passes.
    constexpr const char* kPassed = "PASSED.* 1 test";

    /// Starts `program`, a link to this program or a copy, with the only test `test`. For an EXPECT_EXIT().
    [[noreturn]] void start(const std::filesystem::path& program, const std::string& test)
    {
        std::string name = program.string();
        std::string brief = "--gtest_brief=1";
        std::string filter = "--gtest_filter=SystemPathsTests." + test;
        const std::array<char*, 4> arguments = {name.data(), brief.data(), filter.data(), nullptr};
        ::dup2(STDERR_FILENO, STDOUT_FILENO);
        ::execv(program.c_str(), arguments.data());
        std::_Exit(kRefused);
    }

    /// Exits with the result of `check` in the root folder `root`, or kRefused when the system refuses this root folder.
    [[noreturn]] void checkInRoot(const std::filesystem::path& root, bool (*check)())
    {
        // chroot() needs to be root, or a new user namespace.
        if (::unshare(CLONE_NEWUSER) == -1 || ::chroot(root.c_str()) == -1 || ::chdir("/") == -1)
            std::_Exit(kRefused);
        std::_Exit(check() ? EXIT_SUCCESS : EXIT_FAILURE);
    }

    /// Expects `check` to be `true` in the root folder `root`; skips the test when the system refuses this root folder.
    void expectInRoot(const std::filesystem::path& root, bool (*check)())
    {
        bool refused = false;
        const auto succeeds = [&refused](int status) {
            refused = testing::ExitedWithCode(kRefused)(status);
            return refused || testing::ExitedWithCode(EXIT_SUCCESS)(status);
        };

        EXPECT_EXIT(checkInRoot(root, check), succeeds, "");
        if (refused)
            GTEST_SKIP() << "this user may not change its root folder here";
    }

}

TEST(SystemPathsTests, ResolvesTheLinkTheProgramIsStartedThrough)
{
    const auto program = System::executablePath();
    ASSERT_TRUE(program);
    const ScratchFolder folder;
    const std::filesystem::path link = folder.path() / "app";
    std::filesystem::create_symlink(*program, link);

    EXPECT_EXIT(start(link, "GivesTheCanonicalPathOfTheProgram"), testing::ExitedWithCode(EXIT_SUCCESS), kPassed);
}

TEST(SystemPathsTests, GivesALongPathWhole)
{
    constexpr int kDepth = 8;
    constexpr int kNameSize = 200;

    const auto program = System::executablePath();
    ASSERT_TRUE(program);
    const ScratchFolder folder;
    std::filesystem::path path = folder.path();
    for (int depth = 0; depth < kDepth; ++depth)
        path /= std::string(kNameSize, 'd');
    std::filesystem::create_directories(path);
    path /= program->filename();
    std::filesystem::copy_file(*program, path);

    EXPECT_EXIT(start(path, "GivesTheCanonicalPathOfTheProgram"), testing::ExitedWithCode(EXIT_SUCCESS), kPassed);
}

TEST(SystemPathsTests, KeepsANameThatEndsLikeADeletedOne)
{
    const auto program = System::executablePath();
    ASSERT_TRUE(program);
    const ScratchFolder folder;
    const std::filesystem::path path = folder.path() / "NVLibSystemTests.copy (deleted)";   // the suffix of a deleted file in /proc
    std::filesystem::copy_file(*program, path);

    EXPECT_EXIT(start(path, "GivesTheCanonicalPathOfTheProgram"), testing::ExitedWithCode(EXIT_SUCCESS), kPassed);
}

TEST(SystemPathsTests, ReportsAProgramDeletedSinceItStarted)
{
    const auto program = System::executablePath();
    ASSERT_TRUE(program);
    if (program->filename() == "copy") {   // the copy started below
        std::filesystem::remove(*program);
        EXPECT_EQ(errorOf(System::executablePath()), std::errc::no_such_file_or_directory);
        EXPECT_EQ(errorOf(System::executableDirectory()), std::errc::no_such_file_or_directory);
        return;
    }

    const ScratchFolder folder;
    const std::filesystem::path copy = folder.path() / "copy";
    std::filesystem::copy_file(*program, copy);

    EXPECT_EXIT(start(copy, "ReportsAProgramDeletedSinceItStarted"), testing::ExitedWithCode(EXIT_SUCCESS), kPassed);
    EXPECT_FALSE(std::filesystem::exists(copy));
}

TEST(SystemPathsTests, ReportsAMissingProc)
{
    const ScratchFolder emptyRoot;
    expectInRoot(emptyRoot.path(), [] { return errorOf(System::executablePath()) == std::errc::no_such_file_or_directory; });
}

// ── homeDirectory(), configDirectory(), cacheDirectory(), dataDirectory() and stateDirectory() ──

namespace {

    constexpr std::array<std::string_view, 5> kUserVariables = {
        "HOME", "XDG_CONFIG_HOME", "XDG_CACHE_HOME", "XDG_DATA_HOME", "XDG_STATE_HOME"};

    /// Unsets the variables of the user's folders, and restores them at the end of its scope.
    class CleanUserVariables final {
    public:
        CleanUserVariables()
        {
            for (const std::string_view name : kUserVariables) {
                if (const auto value = System::getEnv(name))
                    _values.emplace(name, *value);
                EXPECT_TRUE(System::unsetEnv(name));
            }
        }

        ~CleanUserVariables()
        {
            for (const std::string_view name : kUserVariables)
                EXPECT_TRUE(System::unsetEnv(name));
            for (const auto& [name, value] : _values)
                EXPECT_TRUE(System::setEnv(name, value));
        }

        CleanUserVariables(const CleanUserVariables&) = delete;
        CleanUserVariables(CleanUserVariables&&) = delete;
        CleanUserVariables& operator=(const CleanUserVariables&) = delete;
        CleanUserVariables& operator=(CleanUserVariables&&) = delete;

    private:
        std::map<std::string, std::string> _values;
    };

}

TEST(SystemPathsTests, GivesTheFoldersOfTheHomeFolder)
{
    const CleanUserVariables clean;
    ASSERT_TRUE(System::setEnv("HOME", "/home/test"));

    EXPECT_EQ(System::homeDirectory(), "/home/test");
    EXPECT_EQ(System::configDirectory(), "/home/test/.config");
    EXPECT_EQ(System::cacheDirectory(), "/home/test/.cache");
    EXPECT_EQ(System::dataDirectory(), "/home/test/.local/share");
    EXPECT_EQ(System::stateDirectory(), "/home/test/.local/state");
}

TEST(SystemPathsTests, PrefersTheXdgVariables)
{
    const CleanUserVariables clean;
    ASSERT_TRUE(System::setEnv("HOME", "/home/test"));
    ASSERT_TRUE(System::setEnv("XDG_CONFIG_HOME", "/xdg/config"));
    ASSERT_TRUE(System::setEnv("XDG_CACHE_HOME", "/xdg/cache"));
    ASSERT_TRUE(System::setEnv("XDG_DATA_HOME", "/xdg/data"));
    ASSERT_TRUE(System::setEnv("XDG_STATE_HOME", "/xdg/state"));

    EXPECT_EQ(System::homeDirectory(), "/home/test");
    EXPECT_EQ(System::configDirectory(), "/xdg/config");
    EXPECT_EQ(System::cacheDirectory(), "/xdg/cache");
    EXPECT_EQ(System::dataDirectory(), "/xdg/data");
    EXPECT_EQ(System::stateDirectory(), "/xdg/state");
}

TEST(SystemPathsTests, IgnoresAnXdgVariableThatIsNotAnAbsolutePath)
{
    const CleanUserVariables clean;
    ASSERT_TRUE(System::setEnv("HOME", "/home/test"));

    for (const std::string_view value : {"", "relative/cfg", "./cfg", "~/cfg", " /cfg"}) {
        ASSERT_TRUE(System::setEnv("XDG_CONFIG_HOME", value));
        EXPECT_EQ(System::configDirectory(), "/home/test/.config") << value;
    }
}

TEST(SystemPathsTests, ReadsTheVariablesAtEachCall)
{
    const CleanUserVariables clean;
    ASSERT_TRUE(System::setEnv("HOME", "/home/first"));
    EXPECT_EQ(System::configDirectory(), "/home/first/.config");

    ASSERT_TRUE(System::setEnv("HOME", "/home/second"));
    EXPECT_EQ(System::configDirectory(), "/home/second/.config");

    ASSERT_TRUE(System::setEnv("XDG_CONFIG_HOME", "/xdg/config"));
    EXPECT_EQ(System::configDirectory(), "/xdg/config");
}

TEST(SystemPathsTests, GivesTheFoldersAsTheyAreWrittenWithoutATrailingSeparator)
{
    const CleanUserVariables clean;
    ASSERT_TRUE(System::setEnv("HOME", "/home/test/"));
    ASSERT_TRUE(System::setEnv("XDG_CONFIG_HOME", "/xdg/../no such folder/\xC3\xA9t\xC3\xA9//"));   // UTF-8

    EXPECT_EQ(System::homeDirectory(), "/home/test");
    EXPECT_EQ(System::cacheDirectory(), "/home/test/.cache");
    EXPECT_EQ(System::configDirectory(), "/xdg/../no such folder/\xC3\xA9t\xC3\xA9");

    ASSERT_TRUE(System::setEnv("HOME", "/"));   // as in some containers
    EXPECT_EQ(System::homeDirectory(), "/");
    EXPECT_EQ(System::cacheDirectory(), "/.cache");
}

TEST(SystemPathsTests, FindsTheHomeFolderWithoutHome)
{
    const passwd* const user = ::getpwuid(::geteuid());   // NOLINT(concurrency-mt-unsafe): the tests have one thread
    if (user == nullptr)
        GTEST_SKIP() << "this user is not in the password database";
    const std::filesystem::path home = user->pw_dir;

    const CleanUserVariables clean;
    EXPECT_EQ(System::homeDirectory(), home);
    EXPECT_EQ(System::configDirectory(), home / ".config");

    for (const std::string_view value : {"", "relative", "~"}) {
        ASSERT_TRUE(System::setEnv("HOME", value));
        EXPECT_EQ(System::homeDirectory(), home) << value;
    }
}

TEST(SystemPathsTests, ReadsALongEntryOfThePasswordDatabase)
{
    constexpr int kCommentSize = 5000;

    const CleanUserVariables clean;
    const ScratchFolder root;
    std::filesystem::create_directory(root.path() / "etc");
    std::ofstream(root.path() / "etc" / "passwd") << "nobody:x:65534:65534:" << std::string(kCommentSize, 'c') << ":/home/nobody:/bin/sh\n";

    expectInRoot(root.path(), [] { return System::homeDirectory() == "/home/nobody"; });   // 65534: the user of a new namespace
}

TEST(SystemPathsTests, GivesNothingForAUserWithoutAHomeFolder)
{
    const CleanUserVariables clean;
    const ScratchFolder emptyRoot;

    expectInRoot(emptyRoot.path(), [] {
        return System::homeDirectory() == std::nullopt && System::configDirectory() == std::nullopt && System::setEnv("XDG_CONFIG_HOME", "/cfg")
            && System::configDirectory() == "/cfg" && System::cacheDirectory() == std::nullopt;
    });
}

#endif
