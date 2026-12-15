#include <NVLib/System/Terminal.hpp>

#include <gtest/gtest.h>

#if defined(__linux__)
#include "Support.hpp"

#include <NVLib/System/Environment.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <functional>
#include <initializer_list>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

#include <fcntl.h>
#include <pty.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace System = NVLib::System;

#if defined(__linux__)

namespace Tests = NVLib::System::Tests;

// ── isTerminal() and terminalSize() ─────────────────────────────────────────────────────────────

namespace {

    using Stream = System::StandardStream;

    constexpr std::array kStreams = {Stream::Input, Stream::Output, Stream::Error};
    constexpr System::TerminalSize kSize = {.columns = 100, .rows = 30};

    /// Runs `check` in a child process where the streams `terminals` are a terminal of this `size`, and the others `/dev/null`.
    void runInTerminal(std::initializer_list<Stream> terminals, const std::function<void()>& check, System::TerminalSize size = kSize)
    {
        Tests::runInChild([&terminals, &check, size] {
            const winsize window = {.ws_row = size.rows, .ws_col = size.columns, .ws_xpixel = 0, .ws_ypixel = 0};
            int emulator = -1;
            int terminal = -1;
            ASSERT_EQ(::openpty(&emulator, &terminal, nullptr, nullptr, &window), 0);
            const int null = ::open("/dev/null", O_RDWR);   // NOLINT(cppcoreguidelines-pro-type-vararg): the POSIX API
            const int errors = ::dup(STDERR_FILENO);        // where the test reads the failures
            ASSERT_TRUE(null != -1 && errors != -1);

            for (const Stream stream : kStreams)
                ASSERT_NE(::dup2(std::ranges::contains(terminals, stream) ? terminal : null, static_cast<int>(stream)), -1);
            check();
            ASSERT_NE(::dup2(errors, STDERR_FILENO), -1);
        });
    }

}

TEST(SystemTerminalTests, TellsWhichStreamIsATerminal)
{
    for (const Stream terminal : kStreams) {
        SCOPED_TRACE(static_cast<int>(terminal));
        runInTerminal({terminal}, [terminal] {
            for (const Stream stream : kStreams) {
                EXPECT_EQ(System::isTerminal(stream), stream == terminal);
                EXPECT_EQ(System::terminalSize(stream).has_value(), stream == terminal);
            }
        });
    }
}

TEST(SystemTerminalTests, GivesNothingForAValueOutsideTheEnumeration)
{
    runInTerminal({Stream::Input, Stream::Output, Stream::Error}, [] {
        for (unsigned value = 3; value <= std::numeric_limits<std::uint8_t>::max(); ++value) {   // other descriptors of the terminal too
            EXPECT_FALSE(System::isTerminal(static_cast<Stream>(value)));
            EXPECT_FALSE(System::terminalSize(static_cast<Stream>(value)));
        }
    });
}

TEST(SystemTerminalTests, GivesTheSizeOfTheTerminal)
{
    constexpr std::uint16_t kLargest = std::numeric_limits<std::uint16_t>::max();

    for (const System::TerminalSize size : {kSize, System::TerminalSize{.columns = 1, .rows = kLargest}})
        runInTerminal(
            {Stream::Output},
            [size] {
                const auto output = System::terminalSize().value_or(System::TerminalSize{});   // the output by default
                EXPECT_EQ(output.columns, size.columns);
                EXPECT_EQ(output.rows, size.rows);
            },
            size);
}

TEST(SystemTerminalTests, FollowsTheSizeOfTheTerminal)
{
    runInTerminal({Stream::Output}, [] {
        EXPECT_EQ(System::terminalSize().value_or(System::TerminalSize{}).columns, kSize.columns);

        const winsize wider = {.ws_row = kSize.rows, .ws_col = 2 * kSize.columns, .ws_xpixel = 0, .ws_ypixel = 0};
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg,misc-include-cleaner): the C API; TIOCSWINSZ is in <sys/ioctl.h>
        ASSERT_EQ(::ioctl(STDOUT_FILENO, TIOCSWINSZ, &wider), 0);
        EXPECT_EQ(System::terminalSize().value_or(System::TerminalSize{}).columns, 2 * kSize.columns);
    });
}

TEST(SystemTerminalTests, GivesNoSizeForATerminalWithoutOne)
{
    for (const System::TerminalSize size : {System::TerminalSize{}, {.columns = 0, .rows = kSize.rows}, {.columns = kSize.columns, .rows = 0}})
        runInTerminal(
            {Stream::Output},
            [] {
                EXPECT_TRUE(System::isTerminal(Stream::Output));
                EXPECT_FALSE(System::terminalSize());
            },
            size);
}

TEST(SystemTerminalTests, SeesNoTerminalInAFileAPipeOrAClosedStream)
{
    const auto expectNoTerminal = [] {
        EXPECT_FALSE(System::isTerminal(Stream::Input));
        EXPECT_FALSE(System::terminalSize(Stream::Input));
    };

    Tests::runInChild([&expectNoTerminal] {
        const int file = ::open("/proc/self/exe", O_RDONLY);   // NOLINT(cppcoreguidelines-pro-type-vararg): the POSIX API
        ASSERT_NE(file, -1);
        ASSERT_EQ(::dup2(file, STDIN_FILENO), STDIN_FILENO);
        expectNoTerminal();

        std::array<int, 2> pipe{};
        ASSERT_EQ(::pipe(pipe.data()), 0);
        ASSERT_EQ(::dup2(pipe.front(), STDIN_FILENO), STDIN_FILENO);
        expectNoTerminal();

        ASSERT_EQ(::close(STDIN_FILENO), 0);   // as in some services
        expectNoTerminal();
    });
}

// ── supportsColor() ─────────────────────────────────────────────────────────────────────────────

namespace {

    constexpr std::array<std::string_view, 4> kVariables = {"NO_COLOR", "FORCE_COLOR", "CLICOLOR_FORCE", "TERM"};

    struct Variable final {
        std::string_view name;
        std::string_view value;
    };

    /// What supportsColor() gives for an output that is a terminal, and for one that is a file.
    struct Colors final {
        bool terminal = false;
        bool file = false;
    };

    /// Sets these `variables`, and unsets the others of kVariables.
    void setOnly(std::initializer_list<Variable> variables)
    {
        for (const std::string_view name : kVariables)
            ASSERT_TRUE(System::unsetEnv(name));
        for (const Variable& variable : variables)
            ASSERT_TRUE(System::setEnv(variable.name, variable.value));
    }

    /// Expects these `colors` when only these `variables` are set.
    void expectColors(std::initializer_list<Variable> variables, Colors colors)
    {
        std::string trace = "with";
        for (const Variable& variable : variables)
            trace += std::format(" {}={}", variable.name, variable.value);
        SCOPED_TRACE(trace);

        runInTerminal({Stream::Output}, [&variables, colors] {
            setOnly(variables);
            EXPECT_EQ(System::supportsColor(), colors.terminal);   // the output by default
        });
        runInTerminal({Stream::Input, Stream::Error}, [&variables, colors] {
            setOnly(variables);
            EXPECT_EQ(System::supportsColor(), colors.file);
        });
    }

}

TEST(SystemTerminalTests, ColorsATerminalOnly)
{
    expectColors({}, {.terminal = true, .file = false});
    expectColors({{.name = "TERM", .value = "xterm-256color"}}, {.terminal = true, .file = false});
    expectColors({{.name = "TERM", .value = "dumb"}}, {.terminal = false, .file = false});
}

TEST(SystemTerminalTests, NeverColorsWithNoColor)
{
    expectColors({{.name = "NO_COLOR", .value = "1"}}, {.terminal = false, .file = false});
    expectColors({{.name = "NO_COLOR", .value = "0"}}, {.terminal = false, .file = false});   // whatever its value
    expectColors({{.name = "NO_COLOR", .value = "1"}, {.name = "FORCE_COLOR", .value = "1"}}, {.terminal = false, .file = false});
}

TEST(SystemTerminalTests, ColorsAFileWhenTheUserForcesIt)
{
    for (const std::string_view name : {"FORCE_COLOR", "CLICOLOR_FORCE"}) {
        expectColors({{.name = name, .value = "1"}}, {.terminal = true, .file = true});
        expectColors({{.name = name, .value = "true"}, {.name = "TERM", .value = "dumb"}}, {.terminal = true, .file = true});
    }
    expectColors({{.name = "FORCE_COLOR", .value = "0"}, {.name = "CLICOLOR_FORCE", .value = "1"}}, {.terminal = true, .file = true});
}

TEST(SystemTerminalTests, IgnoresAnEmptyVariableAndAForceOfZero)
{
    for (const std::string_view name : kVariables)
        expectColors({{.name = name, .value = ""}}, {.terminal = true, .file = false});
    for (const std::string_view name : {"FORCE_COLOR", "CLICOLOR_FORCE"})
        expectColors({{.name = name, .value = "0"}}, {.terminal = true, .file = false});
}

TEST(SystemTerminalTests, AnswersForTheStreamAndTheVariablesOfEachCall)
{
    runInTerminal({Stream::Error}, [] {
        setOnly({});
        EXPECT_FALSE(System::supportsColor(Stream::Output));
        EXPECT_TRUE(System::supportsColor(Stream::Error));

        setOnly({{.name = "NO_COLOR", .value = "1"}});
        EXPECT_FALSE(System::supportsColor(Stream::Error));
    });
}

#endif
