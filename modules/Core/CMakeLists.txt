add_library(NVLib_Core)
add_library(NVLib::Core ALIAS NVLib_Core)
nvlib_set_module_defaults(NVLib_Core)

# ── <NVLib/Core/VersionConfig.hpp>: the version macros, from project() only ──
configure_file(cmake/VersionConfig.hpp.in generated/NVLib/Core/VersionConfig.hpp @ONLY)

add_subdirectory(src)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()
