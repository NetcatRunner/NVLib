target_sources(NVLib_System PRIVATE
    Environment.cpp
    Paths.cpp
)

# ── The system calls: one folder per system, Unsupported/ for what a system does not implement ──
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
