add_library(data INTERFACE scalar.h signal_type.h data.h signal.h image.h sound.h
            spectrum.h plot_labels.h series.h)
target_include_directories(data INTERFACE ${PROJECT_SOURCE_DIR}/src)