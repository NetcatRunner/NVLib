if(NVLIB_BUILD_TESTS)
    find_package(GTest CONFIG REQUIRED)
    include(GoogleTest)
endif()

# ── The modules, in dependency order: a module uses only the modules before it ──
add_subdirectory(Core)
add_subdirectory(Hash)
add_subdirectory(Maths)
add_subdirectory(String)
add_subdirectory(System)
add_subdirectory(FileSystem)
add_subdirectory(Utility)
add_subdirectory(Memory)
add_subdirectory(Encoding)
add_subdirectory(Uuid)
add_subdirectory(Unicode)

# ── NVLib::NVLib: every module, and <NVLib/NVLib.hpp> that includes them all ──
add_library(NVLib INTERFACE)
add_library(NVLib::NVLib ALIAS NVLib)

target_include_directories(NVLib INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_link_libraries(NVLib INTERFACE NVLib::Core NVLib::Hash NVLib::Maths NVLib::String NVLib::System NVLib::FileSystem NVLib::Utility NVLib::Memory NVLib::Encoding NVLib::Uuid NVLib::Unicode)
