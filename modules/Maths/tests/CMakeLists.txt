add_executable(NVLibMathsTests
    AngleTests.cpp
    BoxTests.cpp
    CheckedTests.cpp
    CompareTests.cpp
    ConceptsTests.cpp
    ConstantsTests.cpp
    EasingTests.cpp
    FormatTests.cpp
    IntegerTests.cpp
    MatrixTests.cpp
    QuaternionTests.cpp
    RandomTests.cpp
    ScalarTests.cpp
    StatisticsTests.cpp
    TransformTests.cpp
    VectorTests.cpp
)
target_link_libraries(NVLibMathsTests PRIVATE NVLib::Maths NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibMathsTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS Maths)
