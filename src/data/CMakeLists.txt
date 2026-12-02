add_library(data INTERFACE scalar.h data.h signal.h image.h sound.h
        spectrum.h plotlabels.h)
target_include_directories(data INTERFACE ${PROJECT_SOURCE_DIR}/src)