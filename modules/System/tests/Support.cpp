#include "Support.hpp"

#include <gtest/gtest-spi.h>
#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <string>
#include <system_error>

#include <sched.h>
#include <stdlib.h>   // NOLINT(modernize-deprecated-headers): mkdtemp() is POSIX, in <stdlib.h> only
#include <unistd.h>

namespace NVLib::System::Tests {

    namespace {

        constexpr int kRefused = 2;

        /// Runs `check`, then exits with its result. GoogleTest is silent in a child process: the failures go to the error
        /// output, which the test shows.
        [[noreturn]] void checkAndExit(const std::function<void()>& check)
        {
            testing::TestPartResultArray failures;
            {
                const testing::ScopedFakeTestPartResultReporter reporter(&failures);
                check();
            }
            for (int index = 0; index < failures.size(); ++index)
                std::cerr << failures.GetTestPartResult(index);
            std::_Exit(failures.size() == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
        }

        /// Does the same in the root folder `root`, or exits with kRefused.
        [[noreturn]] void checkInRootAndExit(const std::filesystem::path& root, const std::function<void()>& check)
        {
            // chroot() needs to be root, or a new user namespace.
            if (::unshare(CLONE_NEWUSER) == -1 || ::chroot(root.c_str()) == -1 || ::chdir("/") == -1)
                std::_Exit(kRefused);
            checkAndExit(check);
        }

    }

    ScratchFolder::ScratchFolder()
    {
        std::string name = (std::filesystem::canonical(std::filesystem::temp_directory_path()) / "nvlib-system-XXXXXX").string();
        EXPECT_NE(::mkdtemp(name.data()), nullptr);
        _path = name;
    }

    ScratchFolder::~ScratchFolder()
    {
        std::error_code ignored;
        std::filesystem::remove_all(_path, ignored);
    }

    void runInChild(const std::function<void()>& check)
    {
        EXPECT_EXIT(checkAndExit(check), testing::ExitedWithCode(EXIT_SUCCESS), "");
    }

    void runOnMachine(std::initializer_list<File> files, const std::function<void()>& check)
    {
        const ScratchFolder root;
        for (const File& file : files) {
            const std::filesystem::path path = root.path() / file.path;
            std::filesystem::create_directories(path.parent_path());
            std::ofstream(path) << file.text;
        }

        bool refused = false;
        const auto succeeds = [&refused](int status) {
            refused = testing::ExitedWithCode(kRefused)(status);
            return refused || testing::ExitedWithCode(EXIT_SUCCESS)(status);
        };
        EXPECT_EXIT(checkInRootAndExit(root.path(), check), succeeds, "");
        if (refused)
            GTEST_SKIP() << "this user may not change its root folder here";
    }

}
