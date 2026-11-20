cmake_minimum_required(VERSION 3.10)
project(PCSC_project)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(Data_Family)

add_executable(PCSC_project src/main.cpp)

target_link_libraries(PCSC_project PRIVATE data_family)
