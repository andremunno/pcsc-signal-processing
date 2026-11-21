add_library(io STATIC
        pgm_reader.cpp
        pgm_writer.cpp
        wav_reader.cpp
        wav_writer.cpp
)
target_link_libraries(io PUBLIC data)
target_compile_options(io PRIVATE -Wall -Wextra -Wpedantic)