add_library(NVLib_Unicode INTERFACE)
add_library(NVLib::Unicode ALIAS NVLib_Unicode)
target_link_libraries(NVLib_Unicode INTERFACE NVLib::Core)
nvlib_set_module_defaults(NVLib_Unicode)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(NVLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
