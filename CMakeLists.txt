cmake_minimum_required(VERSION 3.28)

project(NVLib
    VERSION 0.5.0
    DESCRIPTION "Versatile C++23 library, in modules"
    HOMEPAGE_URL "https://github.com/NetcatRunner/NVLib"
    LANGUAGES CXX
)

include(GNUInstallDirs)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

include(NVLibOptions)
include(NVLibFlags)
include(NVLibModule)

if(NVLIB_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(modules)

if(NVLIB_INSTALL)
    include(NVLibInstall)
endif()
