add_executable(NVLibUnicodeTests
    CodePointTests.cpp
)
target_link_libraries(NVLibUnicodeTests PRIVATE NVLib::Unicode NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibUnicodeTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS Unicode)
