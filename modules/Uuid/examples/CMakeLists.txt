foreach(example IN ITEMS Format Type V4 V7)
    add_executable(NVLibUuid${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibUuid${example}Example PRIVATE NVLib::Uuid NVLib::Flags)
endforeach()
