include_guard(GLOBAL)

include(GenerateExportHeader)

# Before 1.0, a minor version may break the ABI: the soname carries it (libNVLibString.so.0.4).
if(PROJECT_VERSION_MAJOR EQUAL 0)
    set(NVLIB_SOVERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR})
else()
    set(NVLIB_SOVERSION ${PROJECT_VERSION_MAJOR})
endif()

# ── nvlib_set_module_defaults(NVLib_<Name>): what every module shares, called after its target_link_libraries() ──
function(nvlib_set_module_defaults target)
    string(REPLACE "NVLib_" "" name ${target})
    string(TOUPPER ${name} upper)
    get_target_property(type ${target} TYPE)
    get_target_property(links ${target} INTERFACE_LINK_LIBRARIES)

    # No cycle: a module uses only the modules that modules/CMakeLists.txt adds before it.
    foreach(link IN LISTS links)
        if(link MATCHES "^NVLib::" AND NOT TARGET ${link})
            message(FATAL_ERROR "NVLib: ${name} uses ${link}, which modules/CMakeLists.txt adds after ${name}")
        endif()
    endforeach()

    # ── Every module: NVLib::<Name>, C++23, its include/ folder ──
    set(scope PUBLIC)
    if(type STREQUAL "INTERFACE_LIBRARY")
        set(scope INTERFACE)
    endif()
    set_target_properties(${target} PROPERTIES EXPORT_NAME ${name})
    target_compile_features(${target} ${scope} cxx_std_23)
    target_include_directories(${target} ${scope}
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )
    if(scope STREQUAL "INTERFACE")
        return()
    endif()

    # ── A compiled module: libNVLib<Name>, its version, hidden symbols, NVLIB_<NAME>_API, the flags of NVLib ──
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME               NVLib${name}
        VERSION                   ${PROJECT_VERSION}
        SOVERSION                 ${NVLIB_SOVERSION}
        CXX_VISIBILITY_PRESET     hidden
        VISIBILITY_INLINES_HIDDEN ON
    )
    generate_export_header(${target}
        EXPORT_MACRO_NAME NVLIB_${upper}_API
        EXPORT_FILE_NAME  generated/NVLib/${name}/Export.hpp
        STATIC_DEFINE     NVLIB_${upper}_STATIC
    )
    if(type STREQUAL "STATIC_LIBRARY")
        target_compile_definitions(${target} PUBLIC NVLIB_${upper}_STATIC)
    endif()
    target_include_directories(${target}
        PUBLIC  $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated>
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
    )
    target_link_libraries(${target} PRIVATE $<BUILD_INTERFACE:NVLib::Flags>)
endfunction()
