add_library(data INTERFACE data.h signal.h image.h)
target_include_directories(data INTERFACE ${PROJECT_SOURCE_DIR}/src)