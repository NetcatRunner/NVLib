add_library(NVLib_Encoding INTERFACE)
add_library(NVLib::Encoding ALIAS NVLib_Encoding)
target_link_libraries(NVLib_Encoding INTERFACE NVLib::Core)
nvlib_set_module_defaults(NVLib_Encoding)

if(NVLIB_BUILD_TESTS)
    add_subdirectory(tests)
endif()

if(NVLIB_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
