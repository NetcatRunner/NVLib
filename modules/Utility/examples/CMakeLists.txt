foreach(example IN ITEMS Align BitField Bits Flags)
    add_executable(NVLibUtility${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibUtility${example}Example PRIVATE NVLib::Utility NVLib::Flags)
endforeach()
