add_executable(NVLibCoreTests
    VersionTests.cpp
)
target_link_libraries(NVLibCoreTests PRIVATE NVLib::Core NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibCoreTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS Core)
