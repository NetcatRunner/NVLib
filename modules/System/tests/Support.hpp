/// @file
/// @brief What the Linux tests of NVLib::System share: a scratch folder, a child process and another machine.

#pragma once

#include <filesystem>
#include <functional>
#include <initializer_list>
#include <string_view>

namespace NVLib::System::Tests {

    /// A new folder, removed at the end of its scope.
    class ScratchFolder final {
    public:
        ScratchFolder();
        ~ScratchFolder();

        ScratchFolder(const ScratchFolder&) = delete;
        ScratchFolder(ScratchFolder&&) = delete;
        ScratchFolder& operator=(const ScratchFolder&) = delete;
        ScratchFolder& operator=(ScratchFolder&&) = delete;

        [[nodiscard]] const std::filesystem::path& path() const noexcept { return _path; }

    private:
        std::filesystem::path _path;
    };

    /// A file of another machine: its path from the root folder, and its content.
    struct File final {
        std::string_view path;
        std::string_view text;
    };

    /// Runs `check` in a child process, so that what it changes stays there. The test fails with the `EXPECT_…` of `check`.
    void runInChild(const std::function<void()>& check);

    /// Runs `check` as runInChild(), on a machine that has only these `files`: the root folder of the child process is a
    /// scratch one. Skips the test when the system refuses it.
    void runOnMachine(std::initializer_list<File> files, const std::function<void()>& check);

}
