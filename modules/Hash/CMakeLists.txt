add_library(NVLib_Hash INTERFACE)
add_library(NVLib::Hash ALIAS NVLib_Hash)
target_link_libraries(NVLib_Hash INTERFACE NVLib::Core)
nvlib_set_module_defaults(NVLib_Hash)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(NVLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
