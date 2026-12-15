#include <NVLib/FileSystem/Glob.hpp>
#include <NVLib/FileSystem/File.hpp>
#include <NVLib/FileSystem/Temporary.hpp>

#include <gtest/gtest.h>

#include <expected>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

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

    /// The paths from `root` of the entries glob() finds, in its order; the error's message when it fails.
    Names found(const std::filesystem::path& root, std::string_view pattern)
    {
        const auto entries = Fs::glob(root, pattern);
        if (!entries)
            return {"error: " + entries.error().message()};
        Names names;
        for (const std::filesystem::directory_entry& entry : *entries)
            names.push_back(entry.path().lexically_relative(root).generic_string());
        return names;
    }

    /// A tree of files and folders, removed at the end of the test.
    class FileSystemGlobTests : public testing::Test {   // NOLINT(readability-identifier-naming): a GoogleTest fixture, named as its suite
    protected:
        void SetUp() override
        {
            ASSERT_TRUE(_folder) << _folder.error().message();
            std::error_code error;
            for (const std::string_view folder : {"img/sub", "src/util", "build", "plugins/one", "plugins/two/extra"}) {
                std::filesystem::create_directories(root() / folder, error);
                ASSERT_FALSE(error) << error.message();
            }
            for (const std::string_view file : {"a.png", "b.txt", ".hidden.png", "img/c.png", "img/d.jpg", "img/sub/e.png",
                                                "src/main.cpp", "src/util/x.cpp", "build/gen.cpp", "plugins/one/plugin.json",
                                                "plugins/two/plugin.json", "plugins/two/extra/plugin.json"})
                ASSERT_TRUE(Fs::writeFile(root() / file, "content"));
        }

        [[nodiscard]] const std::filesystem::path& root() const { return _folder->path(); }

    private:
        std::expected<Fs::TemporaryDirectory, std::error_code> _folder = Fs::TemporaryDirectory::create();
    };

}

// ── matchesGlob() ───────────────────────────────────────────────────────────────────────────────

TEST(FileSystemMatchesGlobTests, IsAConstantExpression)
{
    static_assert(Fs::matchesGlob("a.txt", "a.txt"));
    static_assert(Fs::matchesGlob("a.txt", "*.txt"));
    static_assert(Fs::matchesGlob("src/a/b.cpp", "src/**/*.cpp"));
    static_assert(!Fs::matchesGlob("a/b.txt", "*.txt"));
    static_assert(Fs::matchesGlob("b", "[a-c]"));
    SUCCEED();
}

TEST(FileSystemMatchesGlobTests, MatchesLiteralsWhole)
{
    EXPECT_TRUE(Fs::matchesGlob("a.txt", "a.txt"));
    EXPECT_FALSE(Fs::matchesGlob("a.txt", "b.txt"));
    EXPECT_FALSE(Fs::matchesGlob("a.txt", "a.tx"));
    EXPECT_FALSE(Fs::matchesGlob("a.tx", "a.txt"));
    EXPECT_FALSE(Fs::matchesGlob("A.txt", "a.txt"));   // case sensitive
    EXPECT_TRUE(Fs::matchesGlob("a/b", "a/b"));
    EXPECT_FALSE(Fs::matchesGlob("a/b", "b"));         // the whole path, not its end
    EXPECT_FALSE(Fs::matchesGlob("a/b", "a"));
    EXPECT_TRUE(Fs::matchesGlob("/etc/hosts", "/etc/*"));
}

TEST(FileSystemMatchesGlobTests, MatchesAnyCharactersWithAStarButNeverASlash)
{
    EXPECT_TRUE(Fs::matchesGlob("a.txt", "*.txt"));
    EXPECT_TRUE(Fs::matchesGlob(".txt", "*.txt"));
    EXPECT_TRUE(Fs::matchesGlob("a.txt", "*"));
    EXPECT_TRUE(Fs::matchesGlob("abc", "a*c"));
    EXPECT_TRUE(Fs::matchesGlob("ac", "a*c"));
    EXPECT_FALSE(Fs::matchesGlob("abd", "a*c"));
    EXPECT_TRUE(Fs::matchesGlob("abcbc", "*bc"));      // the star retries with more characters
    EXPECT_TRUE(Fs::matchesGlob("aaa", "a*a*a"));
    EXPECT_TRUE(Fs::matchesGlob("abc", "a**c"));       // `**` inside a name is a `*`
    EXPECT_FALSE(Fs::matchesGlob("a/b.txt", "*.txt"));
    EXPECT_FALSE(Fs::matchesGlob("a/c", "a*c"));
}

TEST(FileSystemMatchesGlobTests, MatchesADotFileLikeAnyOther)
{
    EXPECT_TRUE(Fs::matchesGlob(".git", "*"));
    EXPECT_TRUE(Fs::matchesGlob(".hidden.png", "*.png"));
    EXPECT_TRUE(Fs::matchesGlob(".git", "?git"));
}

TEST(FileSystemMatchesGlobTests, MatchesOneCharacterWithAQuestionMark)
{
    EXPECT_TRUE(Fs::matchesGlob("a.txt", "?.txt"));
    EXPECT_FALSE(Fs::matchesGlob(".txt", "?.txt"));
    EXPECT_FALSE(Fs::matchesGlob("ab.txt", "?.txt"));
    EXPECT_FALSE(Fs::matchesGlob("a/b", "a?b"));
    EXPECT_TRUE(Fs::matchesGlob("\xC3\xA9", "??"));   // bytes, not characters: é is two in UTF-8
}

TEST(FileSystemMatchesGlobTests, MatchesACharacterOfAClass)
{
    EXPECT_TRUE(Fs::matchesGlob("b", "[abc]"));
    EXPECT_FALSE(Fs::matchesGlob("d", "[abc]"));
    EXPECT_TRUE(Fs::matchesGlob("m", "[a-z]"));
    EXPECT_FALSE(Fs::matchesGlob("M", "[a-z]"));
    EXPECT_TRUE(Fs::matchesGlob("7", "[a-z0-9]"));
    EXPECT_TRUE(Fs::matchesGlob("M", "[!a-z]"));
    EXPECT_TRUE(Fs::matchesGlob("M", "[^a-z]"));
    EXPECT_FALSE(Fs::matchesGlob("m", "[!a-z]"));
    EXPECT_TRUE(Fs::matchesGlob("]", "[]a]"));        // a `]` first is a member
    EXPECT_TRUE(Fs::matchesGlob("-", "[a-]"));        // a `-` last too
    EXPECT_TRUE(Fs::matchesGlob("file2.log", "file[0-9].log"));
    EXPECT_TRUE(Fs::matchesGlob("\xE9", "[\xE0-\xEF]"));   // bytes compared unsigned
    EXPECT_FALSE(Fs::matchesGlob("a", "[]"));         // `[]` is unclosed: a literal
    EXPECT_TRUE(Fs::matchesGlob("[]", "[]"));
}

TEST(FileSystemMatchesGlobTests, MatchesASpecialCharacterThroughAClass)
{
    EXPECT_TRUE(Fs::matchesGlob("*", "[*]"));
    EXPECT_FALSE(Fs::matchesGlob("a", "[*]"));
    EXPECT_TRUE(Fs::matchesGlob("what?", "what[?]"));
    EXPECT_TRUE(Fs::matchesGlob("[", "["));           // unclosed: a literal
    EXPECT_TRUE(Fs::matchesGlob("[a", "[a"));
    EXPECT_TRUE(Fs::matchesGlob("[x]", "[[]x]"));
}

TEST(FileSystemMatchesGlobTests, MatchesAnyNumberOfComponentsWithTwoStars)
{
    EXPECT_TRUE(Fs::matchesGlob("a.cpp", "**/*.cpp"));          // none
    EXPECT_TRUE(Fs::matchesGlob("x/a.cpp", "**/*.cpp"));
    EXPECT_TRUE(Fs::matchesGlob("x/y/z/a.cpp", "**/*.cpp"));
    EXPECT_TRUE(Fs::matchesGlob("src/b.cpp", "src/**/*.cpp"));
    EXPECT_TRUE(Fs::matchesGlob("src/a/b/c.cpp", "src/**/*.cpp"));
    EXPECT_FALSE(Fs::matchesGlob("lib/b.cpp", "src/**/*.cpp"));
    EXPECT_FALSE(Fs::matchesGlob("src/b.hpp", "src/**/*.cpp"));
    EXPECT_TRUE(Fs::matchesGlob("a/b/c", "**"));
    EXPECT_TRUE(Fs::matchesGlob("a", "a/**"));
    EXPECT_TRUE(Fs::matchesGlob("a/b/c", "a/**"));
    EXPECT_TRUE(Fs::matchesGlob("a/x/b/y/c", "a/**/b/**/c"));
    EXPECT_FALSE(Fs::matchesGlob("a/x/b/y/d", "a/**/b/**/c"));
    EXPECT_TRUE(Fs::matchesGlob("a/b", "**/**/b"));
}

TEST(FileSystemMatchesGlobTests, HandlesEmptyPathsAndPatterns)
{
    EXPECT_TRUE(Fs::matchesGlob("", ""));
    EXPECT_FALSE(Fs::matchesGlob("a", ""));
    EXPECT_FALSE(Fs::matchesGlob("", "a"));
    EXPECT_TRUE(Fs::matchesGlob("", "*"));
    EXPECT_TRUE(Fs::matchesGlob("", "**"));
    EXPECT_TRUE(Fs::matchesGlob("a/", "a/"));
    EXPECT_FALSE(Fs::matchesGlob("a", "a/"));
    EXPECT_FALSE(Fs::matchesGlob("a//b", "a/b"));
}

TEST(FileSystemMatchesGlobTests, StaysFastOnPatternsThatBacktrack)
{
    const std::string name(10'000, 'a');
    EXPECT_FALSE(Fs::matchesGlob(name, "*a*a*a*a*a*a*a*a*b"));
    EXPECT_TRUE(Fs::matchesGlob(name, "*a*a*a*a*a*a*a*a*a"));

    constexpr int kDepth = 1'000;
    std::string deep;
    for (int i = 0; i < kDepth; ++i)
        deep += "a/";
    EXPECT_FALSE(Fs::matchesGlob(deep + "a", "**/**/**/**/b"));
    EXPECT_TRUE(Fs::matchesGlob(deep + "b", "**/**/**/**/b"));
}

// ── glob() ──────────────────────────────────────────────────────────────────────────────────────

TEST_F(FileSystemGlobTests, FindsTheEntriesOfTheFolderThatMatch)
{
    EXPECT_EQ(found(root(), "*.png"), (Names{".hidden.png", "a.png"}));
    EXPECT_EQ(found(root(), "?.txt"), (Names{"b.txt"}));
    EXPECT_EQ(found(root(), "*.gif"), Names());
}

TEST_F(FileSystemGlobTests, FindsEntriesAtAnyDepthWithTwoStars)
{
    EXPECT_EQ(found(root(), "**/*.png"), (Names{".hidden.png", "a.png", "img/c.png", "img/sub/e.png"}));
    EXPECT_EQ(found(root(), "src/**/*.cpp"), (Names{"src/main.cpp", "src/util/x.cpp"}));
    EXPECT_EQ(found(root(), "**/plugin.json"), (Names{"plugins/one/plugin.json", "plugins/two/extra/plugin.json", "plugins/two/plugin.json"}));
}

TEST_F(FileSystemGlobTests, FindsEntriesAtTheDepthOfThePattern)
{
    EXPECT_EQ(found(root(), "plugins/*/plugin.json"), (Names{"plugins/one/plugin.json", "plugins/two/plugin.json"}));
    EXPECT_EQ(found(root(), "*/*.png"), (Names{"img/c.png"}));
}

TEST_F(FileSystemGlobTests, FindsFoldersToo)
{
    EXPECT_EQ(found(root(), "*"), (Names{".hidden.png", "a.png", "b.txt", "build", "img", "plugins", "src"}));
    EXPECT_EQ(found(root(), "plugins/*"), (Names{"plugins/one", "plugins/two"}));
}

TEST_F(FileSystemGlobTests, GivesEntriesThatKnowTheirType)
{
    const auto entries = Fs::glob(root(), "img/*");
    ASSERT_TRUE(entries) << entries.error().message();
    ASSERT_EQ(entries->size(), 3U);
    EXPECT_TRUE((*entries)[0].is_regular_file());   // img/c.png
    EXPECT_TRUE((*entries)[1].is_regular_file());   // img/d.jpg
    EXPECT_TRUE((*entries)[2].is_directory());      // img/sub
    EXPECT_EQ(Fs::readFile((*entries)[0]), "content");   // an entry is a path
}

TEST_F(FileSystemGlobTests, NeverEntersALinkToAFolder)
{
    std::error_code error;
    std::filesystem::create_directory_symlink(root(), root() / "img" / "loop", error);   // a cycle
    ASSERT_FALSE(error) << error.message();

    EXPECT_EQ(found(root(), "**/*.png"), (Names{".hidden.png", "a.png", "img/c.png", "img/sub/e.png"}));
    EXPECT_EQ(found(root(), "img/*"), (Names{"img/c.png", "img/d.jpg", "img/loop", "img/sub"}));   // matched, not entered
}

TEST_F(FileSystemGlobTests, SkipsAFolderItCannotRead)
{
    const std::filesystem::path locked = root() / "img" / "sub";
    std::error_code error;
    std::filesystem::permissions(locked, Perms::none, error);
    ASSERT_FALSE(error) << error.message();
    std::error_code listError;
    static_cast<void>(std::filesystem::directory_iterator(locked, listError));   // fails when permissions apply

    const Names names = found(root(), "**/*.png");
    std::filesystem::permissions(locked, Perms::owner_all, error);   // so that the folder can be removed
    if (!listError)
        GTEST_SKIP() << "permissions are not enforced here (root, or a file system without them)";

    EXPECT_EQ(names, (Names{".hidden.png", "a.png", "img/c.png"}));
}

TEST_F(FileSystemGlobTests, ReportsAFolderItCannotList)
{
    EXPECT_EQ(errorOf(Fs::glob(root() / "missing", "*")), std::errc::no_such_file_or_directory);
    EXPECT_EQ(errorOf(Fs::glob(root() / "a.png", "*")), std::errc::not_a_directory);
}

TEST_F(FileSystemGlobTests, FindsNothingForAnEmptyOrAbsolutePattern)
{
    EXPECT_EQ(found(root(), ""), Names());
    EXPECT_EQ(found(root(), "/a.png"), Names());   // a pattern is a path from the folder
}
