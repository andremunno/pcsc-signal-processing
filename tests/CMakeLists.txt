# Unit tests (GoogleTest). Every TEST is registered in CTest by
# gtest_discover_tests, so "ctest" runs and reports each of them.
include(GoogleTest)

add_executable(unit_tests
        data_test.cpp
        signal_test.cpp
        fft_test.cpp
        spectrum_test.cpp
        mask_test.cpp
        fourier_filter_test.cpp
        histogram_test.cpp
        contour_test.cpp
        io_test.cpp
        config_test.cpp
        pipeline_test.cpp
        factory_test.cpp
        run_test.cpp)

# orchestration brings every module of the program (data, io, processing,
# analysis); gtest_main provides the main() that runs all the tests
target_link_libraries(unit_tests PRIVATE orchestration GTest::gtest_main)
target_include_directories(unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(unit_tests PRIVATE -Wall -Wextra -Wpedantic)

gtest_discover_tests(unit_tests)

# ---- Tests of the executable itself ----------------------------------------
# They run the real program as a user would, from the project root (the paths
# in the examples are relative to it).

# Without its argument, the program prints how to use it
add_test(NAME executable.usage COMMAND signal_processing)
set_tests_properties(executable.usage PROPERTIES
        PASS_REGULAR_EXPRESSION "usage: .* <config.toml>")

# A configuration file that does not exist is reported, not a crash
add_test(NAME executable.missing_config
        COMMAND signal_processing does_not_exist.toml)
set_tests_properties(executable.missing_config PROPERTIES
        PASS_REGULAR_EXPRESSION "does not exist")

# Every example must run to the end (exit code 0). They draw plots, so they
# need gnuplot: without it they are not registered.
if(GNUPLOT_EXECUTABLE)
    file(GLOB EXAMPLE_CONFIGS CONFIGURE_DEPENDS
            ${PROJECT_SOURCE_DIR}/examples/*.toml)
    foreach(config ${EXAMPLE_CONFIGS})
        get_filename_component(name ${config} NAME_WE)
        add_test(NAME example.${name}
                COMMAND signal_processing ${config}
                WORKING_DIRECTORY ${PROJECT_SOURCE_DIR})
    endforeach()
else()
    message(STATUS "gnuplot not found: the examples are not run by ctest")
endif()
