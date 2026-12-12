foreach(example IN ITEMS Fnv1a)
    add_executable(NVLibHash${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibHash${example}Example PRIVATE NVLib::Hash NVLib::Flags)
endforeach()
