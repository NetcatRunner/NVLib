add_library(NVLib_String)
add_library(NVLib::String ALIAS NVLib_String)
target_link_libraries(NVLib_String PUBLIC NVLib::Core NVLib::Hash)
nvlib_set_module_defaults(NVLib_String)

add_subdirectory(src)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(NVLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
