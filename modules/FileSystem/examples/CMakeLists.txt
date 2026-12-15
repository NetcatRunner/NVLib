foreach(example IN ITEMS Directory File FileLock Glob MappedFile Temporary)
    add_executable(NVLibFileSystem${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibFileSystem${example}Example PRIVATE NVLib::FileSystem NVLib::Flags)
endforeach()
