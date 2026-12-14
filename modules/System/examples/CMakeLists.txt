foreach(example IN ITEMS Platform)
    add_executable(NVLibSystem${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibSystem${example}Example PRIVATE NVLib::System NVLib::Flags)
endforeach()
