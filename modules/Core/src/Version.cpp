#include <NVLib/Core/Version.hpp>
#include <NVLib/Core/VersionConfig.hpp>

#include <string_view>

#if defined(__clang__)
#  define NVLIB_COMPILER_NAME "Clang"
#elif defined(__GNUC__)
#  define NVLIB_COMPILER_NAME "GCC"
#elif defined(_MSC_VER)
#  define NVLIB_COMPILER_NAME "MSVC"
#else
#  define NVLIB_COMPILER_NAME "unknown compiler"
#endif

namespace NVLib {

    std::string_view versionString() noexcept
    {
        return NVLIB_VERSION_STRING;
    }

    std::string_view buildDescription() noexcept
    {
        return NVLIB_NAME " " NVLIB_VERSION_STRING " (" NVLIB_COMPILER_NAME ", " NVLIB_CONFIG_NAME ")";
    }
}
