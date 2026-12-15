target_sources(NVLib_FileSystem PRIVATE
    Directory.cpp
    File.cpp
    FileLock.cpp
    Glob.cpp
    MappedFile.cpp
    Temporary.cpp
)

# ── The system calls: one folder per system, Unsupported/ for what a system does not implement ──
if(LINUX)
    target_sources(NVLib_FileSystem PRIVATE Platform/Linux/Platform.cpp)
else()
    target_sources(NVLib_FileSystem PRIVATE Platform/Unsupported/Platform.cpp)
endif()
