add_library(NVLib_Utility INTERFACE)
add_library(NVLib::Utility ALIAS NVLib_Utility)
target_link_libraries(NVLib_Utility INTERFACE NVLib::Core)
nvlib_set_module_defaults(NVLib_Utility)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(NVLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
