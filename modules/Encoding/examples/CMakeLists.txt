foreach(example IN ITEMS Base64 Hex)
    add_executable(NVLibEncoding${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibEncoding${example}Example PRIVATE NVLib::Encoding NVLib::Flags)
endforeach()
