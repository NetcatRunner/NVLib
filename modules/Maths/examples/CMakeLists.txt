foreach(example IN ITEMS Angle Box Checked Compare Constants Easing Format Integer Matrix Quaternion Random Scalar Statistics Transform Vector)
    add_executable(NVLibMaths${example}Example ${example}Example.cpp)
    target_link_libraries(NVLibMaths${example}Example PRIVATE NVLib::Maths NVLib::Flags)
endforeach()
