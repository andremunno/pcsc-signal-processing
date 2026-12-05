add_library(orchestration STATIC
        config.h config.cpp
        factory.h
        pipeline.h
        run.h run.cpp)
target_link_libraries(orchestration PUBLIC data io processing analysis)
target_link_libraries(orchestration PRIVATE tomlplusplus::tomlplusplus)
target_compile_options(orchestration PRIVATE -Wall -Wextra -Wpedantic)