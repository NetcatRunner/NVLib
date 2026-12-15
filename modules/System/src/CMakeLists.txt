target_sources(NVLib_System PRIVATE
    Environment.cpp
    Paths.cpp
)

# The system calls: each Platform/<Subject>.hpp is implemented once per system, in the folder of its name. A system lists
# the subjects it implements, and takes the others from Unsupported/.
if(LINUX)
    target_sources(NVLib_System PRIVATE
        Platform/Linux/Environment.cpp
        Platform/Linux/Paths.cpp
    )
else()
    target_sources(NVLib_System PRIVATE
        Platform/Unsupported/Environment.cpp
        Platform/Unsupported/Paths.cpp
    )
endif()
