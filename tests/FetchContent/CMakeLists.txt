# A client that fetches NVLib; -DFETCHCONTENT_SOURCE_DIR_NVLIB=/path/to/NVLib uses a local checkout instead.
cmake_minimum_required(VERSION 3.28)
project(NVLibConsumer LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(NVLib
    GIT_REPOSITORY https://github.com/NetcatRunner/NVLib.git
    GIT_TAG v0.4.0
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(NVLib)

add_executable(NVLibConsumer main.cpp)
target_link_libraries(NVLibConsumer PRIVATE NVLib::String)
