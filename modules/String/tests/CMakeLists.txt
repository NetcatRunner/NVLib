add_executable(NVLibStringTests
    CaseTests.cpp
    CharTests.cpp
    CompareTests.cpp
    JoinTests.cpp
    ParseTests.cpp
    ReplaceTests.cpp
    SplitTests.cpp
    TrimTests.cpp
)
target_link_libraries(NVLibStringTests PRIVATE NVLib::String NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibStringTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS String)
