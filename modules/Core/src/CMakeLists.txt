target_sources(NVLib_Core PRIVATE
    Version.cpp
)

target_compile_definitions(NVLib_Core PRIVATE NVLIB_CONFIG_NAME="$<CONFIG>")   # the build type, for buildDescription()
