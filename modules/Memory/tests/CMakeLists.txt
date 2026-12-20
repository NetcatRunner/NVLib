add_executable(NVLibMemoryTests
    ArenaObjectTests.cpp
    ArenaTests.cpp
    LinearAllocatorTests.cpp
    LiteralsTests.cpp
    PoolTests.cpp
    ResourceTests.cpp
)
target_link_libraries(NVLibMemoryTests PRIVATE NVLib::Memory NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibMemoryTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS Memory)
