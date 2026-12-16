foreach(example IN ITEMS Combine Crc32 Fnv1a StringHash Wyhash)
    add_executable(NVLibHash${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibHash${example}Example PRIVATE NVLib::Hash NVLib::Flags)
endforeach()
