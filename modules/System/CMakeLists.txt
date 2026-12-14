add_library(NVLib_System)
add_library(NVLib::System ALIAS NVLib_System)
target_link_libraries(NVLib_System PUBLIC NVLib::Core NVLib::String)
nvlib_set_module_defaults(NVLib_System)

add_subdirectory(src)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(NVLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
