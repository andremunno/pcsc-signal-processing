add_subdirectory(data)
add_subdirectory(io)
add_subdirectory(processing)
add_subdirectory(analysis)
add_subdirectory(orchestration)

add_executable(signal_processing main.cpp)
target_link_libraries(signal_processing PRIVATE orchestration)
target_compile_options(signal_processing PRIVATE -Wall -Wextra -Wpedantic)
