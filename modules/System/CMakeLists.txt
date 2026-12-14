add_library(NVLib_System INTERFACE)
add_library(NVLib::System ALIAS NVLib_System)
target_link_libraries(NVLib_System INTERFACE NVLib::Core)
nvlib_set_module_defaults(NVLib_System)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(NVLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
