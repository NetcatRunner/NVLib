add_executable(NVLibUuidTests
    FormatTests.cpp
    TypeTests.cpp
    V4Tests.cpp
    V7Tests.cpp
)
target_link_libraries(NVLibUuidTests PRIVATE NVLib::Uuid NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibUuidTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS Uuid)
