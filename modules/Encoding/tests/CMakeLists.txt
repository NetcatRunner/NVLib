add_executable(NVLibEncodingTests
    Base32Tests.cpp
    Base64Tests.cpp
    HexDumpTests.cpp
    HexTests.cpp
    UrlTests.cpp
)
target_link_libraries(NVLibEncodingTests PRIVATE NVLib::Encoding NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibEncodingTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS Encoding)
