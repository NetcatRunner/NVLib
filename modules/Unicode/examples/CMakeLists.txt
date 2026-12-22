foreach(example IN ITEMS CodePoint)
    add_executable(NVLibUnicode${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibUnicode${example}Example PRIVATE NVLib::Unicode NVLib::Flags)
endforeach()
