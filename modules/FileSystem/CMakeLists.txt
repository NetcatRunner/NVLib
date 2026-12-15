add_library(NVLib_FileSystem)
add_library(NVLib::FileSystem ALIAS NVLib_FileSystem)
target_link_libraries(NVLib_FileSystem PUBLIC NVLib::Core NVLib::String)
nvlib_set_module_defaults(NVLib_FileSystem)

add_subdirectory(src)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(NVLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
