foreach(example IN ITEMS Environment File Platform Temporary)
    add_executable(NVLibSystem${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibSystem${example}Example PRIVATE NVLib::System NVLib::Flags)
endforeach()
