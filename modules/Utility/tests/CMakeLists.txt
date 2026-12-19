add_executable(NVLibUtilityTests
    BitFieldTests.cpp
    BitsTests.cpp
    FlagsTests.cpp
)
target_link_libraries(NVLibUtilityTests PRIVATE NVLib::Utility NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibUtilityTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS Utility)
