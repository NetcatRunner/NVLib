#include <NVLib/System/Paths.hpp>

#include <gtest/gtest.h>

#include <expected>
#include <filesystem>
#include <system_error>

#if defined(__linux__)
#include <array>
#include <cstdlib>
#include <string>

#include <sched.h>
#include <stdlib.h>   // NOLINT(modernize-deprecated-headers): mkdtemp() is POSIX, in <stdlib.h> only
#include <unistd.h>
#endif

namespace System = NVLib::System;

namespace {

    /// The error of `result`, or no error when it holds a value.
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

    /// A new folder, removed with its content at the end of its scope.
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

    /// What GoogleTest writes when the test that start() runs has run, and passed.
    constexpr const char* kPassed = "PASSED.* 1 test";

    /// Replaces this process, the child of an EXPECT_EXIT(), by this same program started through `program`, a link to it or
    /// a copy, which runs only the test `test` and writes its result on stderr.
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

    /// Ends this process, the child of an EXPECT_EXIT(), after a call in the empty root folder `root`, so without `/proc`;
    /// kRefused when the system does not let this user change its root.
    [[noreturn]] void callWithoutProc(const std::filesystem::path& root)
    {
        // A user namespace allows chroot() without being root, where the system allows the namespace itself.
        if (::unshare(CLONE_NEWUSER) == -1 || ::chroot(root.c_str()) == -1 || ::chdir("/") == -1)
            std::_Exit(kRefused);
        std::_Exit(errorOf(System::executablePath()) == std::errc::no_such_file_or_directory ? EXIT_SUCCESS : EXIT_FAILURE);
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
    const std::filesystem::path path = folder.path() / "NVLibSystemTests.copy (deleted)";   // what the kernel adds to a deleted file
    std::filesystem::copy_file(*program, path);

    EXPECT_EXIT(start(path, "GivesTheCanonicalPathOfTheProgram"), testing::ExitedWithCode(EXIT_SUCCESS), kPassed);
}

TEST(SystemPathsTests, ReportsAProgramDeletedSinceItStarted)
{
    const auto program = System::executablePath();
    ASSERT_TRUE(program);
    if (program->filename() == "copy") {   // the copy started below, which deletes itself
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
    const ScratchFolder root;
    bool refused = false;
    const auto succeeds = [&refused](int status) {
        refused = testing::ExitedWithCode(kRefused)(status);
        return refused || testing::ExitedWithCode(EXIT_SUCCESS)(status);
    };

    EXPECT_EXIT(callWithoutProc(root.path()), succeeds, "");
    if (refused)
        GTEST_SKIP() << "this user may not change its root folder here";
}

#endif
