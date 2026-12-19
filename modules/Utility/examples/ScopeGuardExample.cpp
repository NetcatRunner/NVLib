/// @file
/// @brief Closing a handle and undoing a half-made change at the end of the scope, with NVLib::Utility.

#include <NVLib/Utility/ScopeGuard.hpp>

#include <cstdlib>
#include <print>
#include <set>
#include <string>
#include <vector>

namespace Utility = NVLib::Utility;

namespace {

    /// A C library: a handle to open, and to close on every path.
    int openDevice(const char* name)
    {
        std::println("open {}", name);
        return 3;
    }

    void closeDevice(int handle)
    {
        std::println("close {}", handle);
    }

    /// Adds `row` to the table and to its index, or to neither.
    bool addRow(std::vector<std::string>& table, std::set<std::string>& index, const std::string& row)
    {
        table.push_back(row);
        Utility::ScopeGuard removeRow{[&] { table.pop_back(); }};
        if (!index.insert(row).second)
            return false;   // already indexed: the row leaves the table
        removeRow.release();   // kept
        return true;
    }

}

int main()
{
    // The cleanup is written next to what it cleans, and runs at the end of the scope.
    {
        const int device = openDevice("camera");
        NVLIB_DEFER { closeDevice(device); };
        std::println("capture");
    }   // open camera, capture, close 3

    // A change in two steps: undone unless both succeed.
    std::vector<std::string> table;
    std::set<std::string> index;
    const bool added = addRow(table, index, "alice");
    const bool addedTwice = addRow(table, index, "alice");
    std::println("{} {}", added, addedTwice);   // true false
    std::println("{} row", table.size());   // 1 row

    // Several cleanups run in the reverse order.
    {
        NVLIB_DEFER { std::println("unlock"); };
        NVLIB_DEFER { std::println("flush"); };
    }   // flush, unlock

    return EXIT_SUCCESS;
}
