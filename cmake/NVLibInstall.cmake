include_guard(GLOBAL)

include(CMakePackageConfigHelpers)

set(NVLIB_CMAKE_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/NVLib")

install(TARGETS NVLib_Core NVLib_Hash NVLib_Maths NVLib_String NVLib_System NVLib_FileSystem NVLib_Utility NVLib_Memory NVLib_Encoding NVLib_Uuid NVLib_Unicode NVLib EXPORT NVLibTargets)

# Public headers
install(DIRECTORY
    modules/include/
    modules/Core/include/
    modules/Encoding/include/
    modules/FileSystem/include/
    modules/Hash/include/
    modules/Maths/include/
    modules/Memory/include/
    modules/String/include/
    modules/System/include/
    modules/Unicode/include/
    modules/Utility/include/
    modules/Uuid/include/
    "${PROJECT_BINARY_DIR}/modules/Core/generated/"
    "${PROJECT_BINARY_DIR}/modules/FileSystem/generated/"
    "${PROJECT_BINARY_DIR}/modules/Maths/generated/"
    "${PROJECT_BINARY_DIR}/modules/String/generated/"
    "${PROJECT_BINARY_DIR}/modules/System/generated/"
    "${PROJECT_BINARY_DIR}/modules/Uuid/generated/"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.hpp"
)

install(EXPORT NVLibTargets
    NAMESPACE   NVLib::
    DESTINATION ${NVLIB_CMAKE_DIR}
)

configure_package_config_file(
    "${PROJECT_SOURCE_DIR}/cmake/NVLibConfig.cmake.in"
    "${PROJECT_BINARY_DIR}/NVLibConfig.cmake"
    INSTALL_DESTINATION ${NVLIB_CMAKE_DIR}
)

if(PROJECT_VERSION_MAJOR EQUAL 0)
    set(nvlib_compatibility SameMinorVersion)
else()
    set(nvlib_compatibility SameMajorVersion)
endif()
write_basic_package_version_file(
    "${PROJECT_BINARY_DIR}/NVLibConfigVersion.cmake"
    COMPATIBILITY ${nvlib_compatibility}
)

install(FILES
    "${PROJECT_BINARY_DIR}/NVLibConfig.cmake"
    "${PROJECT_BINARY_DIR}/NVLibConfigVersion.cmake"
    DESTINATION ${NVLIB_CMAKE_DIR}
)
