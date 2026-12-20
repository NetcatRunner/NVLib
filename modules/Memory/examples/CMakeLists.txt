foreach(example IN ITEMS LinearAllocator)
    add_executable(NVLibMemory${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibMemory${example}Example PRIVATE NVLib::Memory NVLib::Flags)
endforeach()
