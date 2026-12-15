/// @file
/// @brief Sizing a thread pool, and naming the processor, with NVLib::System.

#include <NVLib/System/Cpu.hpp>

#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <print>
#include <thread>
#include <vector>

namespace System = NVLib::System;

int main()
{
    // A thread per CPU that this process may use: fewer than the machine has under `taskset` or in a container.
    const std::size_t size = System::availableCpuCount();
    std::atomic<std::size_t> started = 0;
    {
        std::vector<std::jthread> pool;
        pool.reserve(size);
        for (std::size_t index = 0; index < size; ++index)
            pool.emplace_back([&started] { ++started; });
    }
    std::println("{} threads on {} CPUs", started.load(), System::cpuCount());   // e.g. 22 threads on 22 CPUs

    // The machine, for a log or a bug report.
    std::println("{}", System::cpuName().value_or("unknown processor"));   // e.g. Intel(R) Core(TM) Ultra 9 185H
    if (const auto cores = System::physicalCoreCount())
        std::println("{} cores", *cores);   // e.g. 11 cores

    return EXIT_SUCCESS;
}
