include_guard(GLOBAL)

# ── Options ──────────────────────────────────────────────────────────────────────────────────────
option(NVLIB_BUILD_TESTS        "Build the unit tests"                                                  ${PROJECT_IS_TOP_LEVEL})
option(NVLIB_BUILD_EXAMPLES     "Build the examples"                                                    ${PROJECT_IS_TOP_LEVEL})
option(NVLIB_INSTALL            "Generate the install rules and the CMake package"                      ${PROJECT_IS_TOP_LEVEL})
option(NVLIB_WERROR             "Treat warnings as errors (ON in the presets, OFF for packagers)"       OFF)
option(NVLIB_SANITIZE_ADDRESS   "AddressSanitizer and LeakSanitizer"                                    OFF)
option(NVLIB_SANITIZE_UNDEFINED "UndefinedBehaviorSanitizer"                                            OFF)
option(NVLIB_SANITIZE_THREAD    "ThreadSanitizer (exclusive with AddressSanitizer)"                     OFF)
option(NVLIB_HARDENING          "Hardened binaries: fortified libc, stack protection, RELRO (OpenSSF)"  OFF)
option(NVLIB_FRAME_POINTERS     "Keep the frame pointers: whole call stacks for perf and crash reports" OFF)

if(NVLIB_SANITIZE_THREAD AND NVLIB_SANITIZE_ADDRESS)
    message(FATAL_ERROR "NVLib: ThreadSanitizer and AddressSanitizer cannot be enabled together")
endif()

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib")
endif()
