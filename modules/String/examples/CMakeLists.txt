foreach(example IN ITEMS Case Char Compare Join Parse Replace Split Trim)
    add_executable(NVLibString${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibString${example}Example PRIVATE NVLib::String NVLib::Flags)
endforeach()
