foreach(example IN ITEMS Base32 Base64 Hex HexDump Url)
    add_executable(NVLibEncoding${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibEncoding${example}Example PRIVATE NVLib::Encoding NVLib::Flags)
endforeach()
