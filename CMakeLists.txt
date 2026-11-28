cmake_minimum_required(VERSION 3.20)
project(PCSC_project)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

include(FetchContent)

FetchContent_Declare(
        dr_libs
        GIT_REPOSITORY https://github.com/mackron/dr_libs.git
        GIT_TAG e381981afa52800b9a3864df548353ff67252fbc
)

FetchContent_MakeAvailable(dr_libs)

FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.17.0)

FetchContent_MakeAvailable(googletest)


add_subdirectory(src)
add_subdirectory(tests)