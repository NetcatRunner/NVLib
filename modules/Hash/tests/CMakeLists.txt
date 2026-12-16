add_executable(NVLibHashTests
    CombineTests.cpp
    Crc32Tests.cpp
    Fnv1aTests.cpp
    StringHashTests.cpp
    WyhashTests.cpp
)
target_link_libraries(NVLibHashTests PRIVATE NVLib::Hash NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibHashTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS Hash)
