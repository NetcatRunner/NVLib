target_sources(NVLib_System PRIVATE
    Cpu.cpp
    Environment.cpp
    Host.cpp
    Memory.cpp
    Paths.cpp
    Terminal.cpp
)

# ── The system calls: one folder per system, Unsupported/ for what a system does not implement ──
if(LINUX)
    target_sources(NVLib_System PRIVATE
        Platform/Linux/Cpu.cpp
        Platform/Linux/Environment.cpp
        Platform/Linux/Host.cpp
        Platform/Linux/Memory.cpp
        Platform/Linux/Paths.cpp
        Platform/Linux/Terminal.cpp
    )
else()
    target_sources(NVLib_System PRIVATE
        Platform/Unsupported/Cpu.cpp
        Platform/Unsupported/Environment.cpp
        Platform/Unsupported/Host.cpp
        Platform/Unsupported/Memory.cpp
        Platform/Unsupported/Paths.cpp
        Platform/Unsupported/Terminal.cpp
    )
endif()
