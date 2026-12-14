add_executable(NVLibSystemTests
    EnvironmentTests.cpp
    FileTests.cpp
    PlatformTests.cpp
    TemporaryTests.cpp
)
target_link_libraries(NVLibSystemTests PRIVATE NVLib::System NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibSystemTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS System)
