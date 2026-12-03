add_library(analysis INTERFACE analysis.h output.h histogram_analysis.h)
target_include_directories(analysis INTERFACE data)