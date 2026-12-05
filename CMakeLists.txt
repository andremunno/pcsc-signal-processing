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

set(GnuPlotIostream_BuildTests OFF CACHE BOOL "" FORCE)
set(GnuPlotIostream_BuildExamples OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        gnuplot_iostream
        GIT_REPOSITORY https://github.com/dstahlke/gnuplot-iostream.git
        GIT_TAG        82b6f0b750c11ef3c857368327751c39b8d856bd)

FetchContent_MakeAvailable(gnuplot_iostream)

FetchContent_Declare(
        tomlplusplus::tomlplusplus
        GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
        GIT_TAG v3.4.0
)

FetchContent_MakeAvailable(tomlplusplus::tomlplusplus)

add_subdirectory(src)
add_subdirectory(tests)