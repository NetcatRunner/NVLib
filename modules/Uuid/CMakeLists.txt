add_library(NVLib_Uuid)
add_library(NVLib::Uuid ALIAS NVLib_Uuid)
target_link_libraries(NVLib_Uuid PUBLIC NVLib::Core)
nvlib_set_module_defaults(NVLib_Uuid)

add_subdirectory(src)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(NVLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
