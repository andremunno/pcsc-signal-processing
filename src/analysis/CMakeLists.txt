add_library(analysis INTERFACE analysis.h output.h)
target_include_directories(analysis INTERFACE data)