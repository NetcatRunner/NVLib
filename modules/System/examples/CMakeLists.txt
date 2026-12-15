foreach(example IN ITEMS Cpu Environment Host Memory Paths Platform Terminal)
    add_executable(NVLibSystem${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibSystem${example}Example PRIVATE NVLib::System NVLib::Flags)
endforeach()
