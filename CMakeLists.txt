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

# External programs and libraries that CMake cannot download: check them here,
# so that a missing one gives a clear message instead of a failure deep inside
# a dependency.

# Boost (iostreams, filesystem) is needed by gnuplot-iostream. It is too big to
# download with FetchContent, so it must be installed on the system.
# CMP0167 NEW: find it through the BoostConfig.cmake that Boost installs, not
# through the old FindBoost module of CMake (removed in CMake 3.30). The
# if(POLICY) skips this on CMake versions older than 3.30, which do not know
# the policy.
if(POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif()
find_package(Boost COMPONENTS iostreams filesystem)
if(NOT Boost_FOUND)
    message(FATAL_ERROR
            "Boost (iostreams, filesystem) not found, but gnuplot-iostream "
            "needs it. Install it first:\n"
            "  macOS:  brew install boost\n"
            "  Ubuntu: sudo apt install libboost-iostreams-dev "
            "libboost-filesystem-dev")
endif()

# gnuplot is only run when a plot is requested: the program builds without it
find_program(GNUPLOT_EXECUTABLE gnuplot)
if(NOT GNUPLOT_EXECUTABLE)
    message(WARNING
            "gnuplot not found: the program builds, but the analyses that "
            "draw a plot will fail. Install it with \"brew install gnuplot\" "
            "(macOS) or \"sudo apt install gnuplot\" (Ubuntu).")
endif()

set(GnuPlotIostream_BuildTests OFF CACHE BOOL "" FORCE)
set(GnuPlotIostream_BuildExamples OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        gnuplot_iostream
        GIT_REPOSITORY https://github.com/dstahlke/gnuplot-iostream.git
        GIT_TAG        82b6f0b750c11ef3c857368327751c39b8d856bd)

FetchContent_MakeAvailable(gnuplot_iostream)

FetchContent_Declare(

        tomlplusplus
        GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
        GIT_TAG v3.4.0
)

FetchContent_MakeAvailable(tomlplusplus)

add_subdirectory(src)
add_subdirectory(tests)