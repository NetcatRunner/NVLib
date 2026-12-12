include_guard(GLOBAL)

# ── NVLib::Flags ──────────────────────────────────────────────────────────────────────────────────────
add_library(NVLibFlags INTERFACE)
add_library(NVLib::Flags ALIAS NVLibFlags)

target_compile_options(NVLibFlags INTERFACE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:
        -Wall -Wextra -Wpedantic
        -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast
        -Wnon-virtual-dtor -Woverloaded-virtual -Wnull-dereference
        -Wdouble-promotion -Wcast-align -Wformat=2 -Wimplicit-fallthrough
        -Wextra-semi -Wunused -Wundef
        -fno-rtti
        $<$<BOOL:${NVLIB_WERROR}>:-Werror>>
    $<$<CXX_COMPILER_ID:GNU>:
        -Wduplicated-cond -Wduplicated-branches -Wlogical-op -Wmisleading-indentation>
    $<$<CXX_COMPILER_ID:MSVC>:
        /W4 /permissive- /utf-8 /Zc:__cplusplus /Zc:preprocessor /GR-
        $<$<BOOL:${NVLIB_WERROR}>:/WX>>
    $<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:GNU,Clang,AppleClang>>:-g>
    $<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:MSVC>>:/Zi>
)

set(nvlib_stdlib_checks "$<OR:$<NOT:$<CONFIG:Release>>,$<BOOL:${NVLIB_HARDENING}>>")

target_compile_definitions(NVLibFlags INTERFACE
    $<${nvlib_stdlib_checks}:_GLIBCXX_ASSERTIONS>
    $<${nvlib_stdlib_checks}:_LIBCPP_HARDENING_MODE=$<IF:$<CONFIG:Release>,_LIBCPP_HARDENING_MODE_FAST,_LIBCPP_HARDENING_MODE_EXTENSIVE>>
    $<$<PLATFORM_ID:Windows>:NOMINMAX WIN32_LEAN_AND_MEAN>
)

# ── Sanitizers ─────────────────────────────
set(nvlib_sanitizers "")
if(NVLIB_SANITIZE_ADDRESS)
    list(APPEND nvlib_sanitizers address)
endif()
if(NVLIB_SANITIZE_UNDEFINED)
    list(APPEND nvlib_sanitizers undefined)
endif()
if(NVLIB_SANITIZE_THREAD)
    list(APPEND nvlib_sanitizers thread)
endif()

if(nvlib_sanitizers AND MSVC)
    if(NOT NVLIB_SANITIZE_ADDRESS)
        message(FATAL_ERROR "MSVC only provides AddressSanitizer")
    endif()
    add_compile_options(/fsanitize=address)
elseif(nvlib_sanitizers)
    list(JOIN nvlib_sanitizers "," nvlib_sanitize)
    add_compile_options(-fsanitize=${nvlib_sanitize} -fno-omit-frame-pointer -fno-sanitize-recover=all)
    add_link_options(-fsanitize=${nvlib_sanitize})
    if(NVLIB_SANITIZE_UNDEFINED)
        add_compile_options(-fno-sanitize=vptr)
        add_link_options(-fno-sanitize=vptr)
    endif()
    message(STATUS "NVLib: sanitizers -> ${nvlib_sanitize}")
endif()

# ── Hardening ────
if(NVLIB_HARDENING AND nvlib_sanitizers)
    message(STATUS "NVLib: NVLIB_HARDENING ignored, sanitizers are on")
elseif(NVLIB_HARDENING AND NOT MSVC)
    set(nvlib_optimized "$<NOT:$<CONFIG:Debug>>")
    add_compile_options(
        "$<${nvlib_optimized}:-U_FORTIFY_SOURCE;-D_FORTIFY_SOURCE=3>"
        -fstack-protector-strong -ftrivial-auto-var-init=zero)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_compile_options(-fstack-clash-protection)
        add_link_options(LINKER:-z,relro,-z,now,-z,noexecstack)
    endif()
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
        add_compile_options(-fcf-protection=full)
    elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
        add_compile_options(-mbranch-protection=standard)
    endif()
    message(STATUS "NVLib: hardening on")
endif()

# ── Frame pointers ──
if(NVLIB_FRAME_POINTERS AND NOT MSVC)
    add_compile_options(-fno-omit-frame-pointer)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64|aarch64|arm64|ARM64)$")
        add_compile_options(-mno-omit-leaf-frame-pointer)
    endif()
endif()
