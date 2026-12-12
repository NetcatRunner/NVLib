#include <NVLib/Core/Version.hpp>

#include <gtest/gtest.h>

#include <format>
#include <string>

TEST(CoreVersionTests, BinaryMatchesHeaders)
{
    const std::string expected = std::format("{}.{}.{}", NVLib::versionMajor(), NVLib::versionMinor(), NVLib::versionPatch());
    EXPECT_EQ(NVLib::versionString(), expected);
}

TEST(CoreVersionTests, BuildDescriptionStartsWithNameAndVersion)
{
    const std::string expected = std::format("NVLib {} (", NVLib::versionString());
    EXPECT_TRUE(NVLib::buildDescription().starts_with(expected));
}
