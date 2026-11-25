add_library(io STATIC
        reader.h
        writer.h
        pgm_reader.h
        pgm_reader.cpp
        pgm_writer.h
        pgm_writer.cpp
        wav_reader.h
        wav_reader.cpp
        wav_writer.h
        wav_writer.cpp
)
target_link_libraries(io PUBLIC data)
target_compile_options(io PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(io SYSTEM PRIVATE ${dr_libs_SOURCE_DIR})