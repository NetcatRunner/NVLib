#include <NVLib/System/Environment.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace System = NVLib::System;

namespace {

    // Prefixed, so that no test touches a real variable.
    constexpr std::string_view kName = "NVLIB_TEST_VALUE";
    constexpr std::string_view kOtherName = "NVLIB_TEST_OTHER";
    constexpr std::string_view kNeverSetName = "NVLIB_TEST_NEVER_SET";

    /// Removes the test variables after each test, even a failed one.
    // NOLINTNEXTLINE(readability-identifier-naming): GoogleTest names the suite after its fixture
    class SystemEnvironmentTests : public testing::Test {
    protected:
        void TearDown() override
        {
            for (const std::string_view name : {kName, kOtherName})
                EXPECT_TRUE(System::unsetEnv(name));
        }
    };

    /// `text`, a '\0' and an `X`.
    std::string withNul(std::string_view text)
    {
        std::string result(text);
        result += '\0';
        result += 'X';
        return result;
    }

}

// ── getEnv(), setEnv() and unsetEnv() ───────────────────────────────────────────────────────────

TEST_F(SystemEnvironmentTests, ReadsBackAValueItSet)
{
    ASSERT_TRUE(System::setEnv(kName, "42"));
    EXPECT_EQ(System::getEnv(kName), "42");
    EXPECT_EQ(System::getEnvAs<int>(kName), 42);
}

TEST_F(SystemEnvironmentTests, GivesNothingForAVariableThatIsNotSet)
{
    EXPECT_EQ(System::getEnv(kNeverSetName), std::nullopt);
}

TEST_F(SystemEnvironmentTests, TellsAnEmptyValueFromAMissingVariable)
{
    ASSERT_TRUE(System::setEnv(kName, ""));
    EXPECT_EQ(System::getEnv(kName), "");

    ASSERT_TRUE(System::unsetEnv(kName));
    EXPECT_EQ(System::getEnv(kName), std::nullopt);
}

TEST_F(SystemEnvironmentTests, ReplacesTheValueOfAVariable)
{
    ASSERT_TRUE(System::setEnv(kName, "first"));
    ASSERT_TRUE(System::setEnv(kName, "second"));
    EXPECT_EQ(System::getEnv(kName), "second");
}

TEST_F(SystemEnvironmentTests, KeepsTheValueByteForByte)
{
    const std::string value = "a=b=c, \"quoted\", ${HOME} \xC3\xA9t\xC3\xA9 \xFF";   // '=', quotes, '$', UTF-8, 0xFF
    ASSERT_TRUE(System::setEnv(kName, value));
    EXPECT_EQ(System::getEnv(kName), value);

    const std::string longValue(100'000, 'x');
    ASSERT_TRUE(System::setEnv(kName, longValue));
    EXPECT_EQ(System::getEnv(kName), longValue);
}

TEST_F(SystemEnvironmentTests, ReadsANameFromAViewWithoutItsEnd)
{
    const std::string names = std::string(kName) + "_AND_MORE";
    const std::string_view name = std::string_view(names).substr(0, kName.size());   // not followed by a '\0'

    ASSERT_TRUE(System::setEnv(name, "view"));
    EXPECT_EQ(System::getEnv(kName), "view");
    EXPECT_EQ(System::getEnv(name), "view");
}

TEST_F(SystemEnvironmentTests, RemovesAMissingVariableWithoutFailing)
{
    EXPECT_TRUE(System::unsetEnv(kNeverSetName));
    EXPECT_EQ(System::getEnv(kNeverSetName), std::nullopt);
}

TEST_F(SystemEnvironmentTests, RefusesAnInvalidName)
{
    EXPECT_FALSE(System::setEnv("", "x"));
    EXPECT_FALSE(System::setEnv("NVLIB_TEST=A", "x"));
    EXPECT_FALSE(System::setEnv(withNul(kName), "x"));

    EXPECT_EQ(System::getEnv(""), std::nullopt);
    EXPECT_EQ(System::getEnv("NVLIB_TEST=A"), std::nullopt);
    EXPECT_EQ(System::getEnv(withNul(kName)), std::nullopt);
    EXPECT_EQ(System::getEnv(kName), std::nullopt);   // not cut at the '\0'

    EXPECT_FALSE(System::unsetEnv(""));
    EXPECT_FALSE(System::unsetEnv("NVLIB_TEST=A"));
    EXPECT_FALSE(System::unsetEnv(withNul(kName)));
}

TEST_F(SystemEnvironmentTests, RefusesAValueWithANul)
{
    ASSERT_TRUE(System::setEnv(kName, "kept"));
    EXPECT_FALSE(System::setEnv(kName, withNul("cut")));
    EXPECT_EQ(System::getEnv(kName), "kept");
}

// ── getEnvAs() ──────────────────────────────────────────────────────────────────────────────────

TEST_F(SystemEnvironmentTests, ConvertsANumber)
{
    ASSERT_TRUE(System::setEnv(kName, "8080"));
    EXPECT_EQ(System::getEnvAs<int>(kName), 8080);
    EXPECT_EQ(System::getEnvAs<std::uint16_t>(kName), 8080);
    EXPECT_EQ(System::getEnvAs<double>(kName), 8080.0);

    ASSERT_TRUE(System::setEnv(kName, " 42 "));
    EXPECT_EQ(System::getEnvAs<int>(kName), 42);

    ASSERT_TRUE(System::setEnv(kName, "0.25"));
    EXPECT_EQ(System::getEnvAs<double>(kName), 0.25);
}

TEST_F(SystemEnvironmentTests, GivesNothingForAValueThatIsNotTheType)
{
    ASSERT_TRUE(System::setEnv(kName, "http"));
    EXPECT_EQ(System::getEnvAs<int>(kName), std::nullopt);

    ASSERT_TRUE(System::setEnv(kName, ""));
    EXPECT_EQ(System::getEnvAs<int>(kName), std::nullopt);

    ASSERT_TRUE(System::setEnv(kName, "-1"));
    EXPECT_EQ(System::getEnvAs<unsigned>(kName), std::nullopt);

    ASSERT_TRUE(System::setEnv(kName, "70000"));
    EXPECT_EQ(System::getEnvAs<std::uint16_t>(kName), std::nullopt);

    ASSERT_TRUE(System::setEnv(kName, "42abc"));
    EXPECT_EQ(System::getEnvAs<int>(kName), std::nullopt);
}

TEST_F(SystemEnvironmentTests, GivesNothingForAVariableThatIsNotSetWhateverTheType)
{
    EXPECT_EQ(System::getEnvAs<int>(kNeverSetName), std::nullopt);
    EXPECT_EQ(System::getEnvAs<double>(kNeverSetName), std::nullopt);
    EXPECT_EQ(System::getEnvAs<bool>(kNeverSetName), std::nullopt);
    EXPECT_EQ(System::getEnvAs<int>(""), std::nullopt);
}

TEST_F(SystemEnvironmentTests, ConvertsABooleanIgnoringCase)
{
    for (const std::string_view yes : {"Yes", "TRUE", "on", "1", " true "}) {
        ASSERT_TRUE(System::setEnv(kName, yes));
        EXPECT_EQ(System::getEnvAs<bool>(kName), true) << yes;
    }
    for (const std::string_view no : {"No", "false", "OFF", "0"}) {
        ASSERT_TRUE(System::setEnv(kName, no));
        EXPECT_EQ(System::getEnvAs<bool>(kName), false) << no;
    }
    for (const std::string_view other : {"maybe", "", "2", "yes!"}) {
        ASSERT_TRUE(System::setEnv(kName, other));
        EXPECT_EQ(System::getEnvAs<bool>(kName), std::nullopt) << other;
    }
}

// ── environment() ───────────────────────────────────────────────────────────────────────────────

TEST_F(SystemEnvironmentTests, ListsTheVariablesOfTheProcess)
{
    ASSERT_TRUE(System::setEnv(kName, "1"));
    ASSERT_TRUE(System::setEnv(kOtherName, "a=b"));

    const auto variables = System::environment();
    EXPECT_TRUE(variables.contains("PATH"));
    EXPECT_FALSE(variables.contains(kNeverSetName));

    const auto value = variables.find(kName);   // a std::string_view: heterogeneous lookup
    ASSERT_NE(value, variables.end());
    EXPECT_EQ(value->second, "1");

    const auto otherValue = variables.find(kOtherName);
    ASSERT_NE(otherValue, variables.end());
    EXPECT_EQ(otherValue->second, "a=b");   // split on the first '='
}

TEST_F(SystemEnvironmentTests, AgreesWithGetEnv)
{
    ASSERT_TRUE(System::setEnv(kName, ""));
    for (const auto& [name, value] : System::environment())
        EXPECT_EQ(System::getEnv(name), value) << name;
}

TEST_F(SystemEnvironmentTests, NoLongerListsARemovedVariable)
{
    ASSERT_TRUE(System::setEnv(kName, "1"));
    ASSERT_TRUE(System::unsetEnv(kName));
    EXPECT_FALSE(System::environment().contains(kName));
}
