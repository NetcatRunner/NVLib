add_library(NVLib_Maths)
add_library(NVLib::Maths ALIAS NVLib_Maths)
target_link_libraries(NVLib_Maths PUBLIC NVLib::Core)
nvlib_set_module_defaults(NVLib_Maths)

add_subdirectory(src)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(NVLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
