# A client of the installed NVLib: cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/install
cmake_minimum_required(VERSION 3.28)
project(NVLibConsumer LANGUAGES CXX)

find_package(NVLib CONFIG REQUIRED COMPONENTS String)

add_executable(NVLibConsumer main.cpp)
target_link_libraries(NVLibConsumer PRIVATE NVLib::String)
