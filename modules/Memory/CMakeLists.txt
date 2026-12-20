add_library(NVLib_Memory INTERFACE)
add_library(NVLib::Memory ALIAS NVLib_Memory)
target_link_libraries(NVLib_Memory INTERFACE NVLib::Core)
nvlib_set_module_defaults(NVLib_Memory)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(NVLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
