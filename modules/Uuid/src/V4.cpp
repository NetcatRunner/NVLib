#include <NVLib/Uuid/V4.hpp>

#include <NVLib/Uuid/Type.hpp>

#include <random>

namespace NVLib::Uuid {

    Uuid generateV4()
    {
        std::random_device system;   // one per call: nothing shared between threads, nothing kept across a fork()
        return generateV4(system);
    }

}
