target_sources(NVLib_FileSystem PRIVATE
    Directory.cpp
    File.cpp
    FileLock.cpp
    Glob.cpp
    MappedFile.cpp
    Temporary.cpp
)

# The system calls, behind Platform/Platform.hpp: one implementation per system, the others give function_not_supported.
if(LINUX)
    target_sources(NVLib_FileSystem PRIVATE Platform/Posix.cpp)
else()
    target_sources(NVLib_FileSystem PRIVATE Platform/Unsupported.cpp)
endif()
