/// @file
/// @brief Writing for a person in a terminal, or for a file or another program, with NVLib::System.

#include <NVLib/System/Terminal.hpp>

#include <cstdlib>
#include <print>
#include <string>

namespace System = NVLib::System;

int main()
{
    // Green in a terminal, unless the user sets NO_COLOR; plain text in a file or in a pipe, as `| cat`.
    if (System::supportsColor())
        std::println("\x1b[32mdone\x1b[0m");   // in a terminal: done, in green
    else
        std::println("done");   // with `| cat`: done

    // A line as wide as the terminal, or 40 columns when there is none.
    const auto size = System::terminalSize().value_or(System::TerminalSize{.columns = 40, .rows = 25});
    std::println("{}", std::string(size.columns, '-'));   // with `| cat`: ----------------------------------------

    // A question, only when someone can answer it.
    if (System::isTerminal(System::StandardStream::Input))
        std::println("overwrite the file? [y/N]");   // started by hand: overwrite the file? [y/N]
    else
        std::println("the file is kept");   // with `< /dev/null`: the file is kept

    return EXIT_SUCCESS;
}
