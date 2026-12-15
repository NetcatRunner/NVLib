add_executable(NVLibSystemTests
    CpuTests.cpp
    EnvironmentTests.cpp
    HostTests.cpp
    MemoryTests.cpp
    PathsTests.cpp
    PlatformTests.cpp
    TerminalTests.cpp
)
if(LINUX)
    target_sources(NVLibSystemTests PRIVATE Support.cpp)
endif()

target_link_libraries(NVLibSystemTests PRIVATE NVLib::System NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibSystemTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS System)
