add_executable(NVLibFileSystemTests
    DirectoryTests.cpp
    FileLockTests.cpp
    FileTests.cpp
    GlobTests.cpp
    MappedFileTests.cpp
    TemporaryTests.cpp
)
target_link_libraries(NVLibFileSystemTests PRIVATE NVLib::FileSystem NVLib::System NVLib::Flags GTest::gtest_main)
gtest_discover_tests(NVLibFileSystemTests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS FileSystem)
