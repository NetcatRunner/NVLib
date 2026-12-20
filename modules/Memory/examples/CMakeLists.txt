foreach(example IN ITEMS Arena ArenaObject LinearAllocator Literals Pool Resource)
    add_executable(NVLibMemory${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibMemory${example}Example PRIVATE NVLib::Memory NVLib::Flags)
endforeach()
