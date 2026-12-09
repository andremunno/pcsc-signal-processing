add_library(analysis STATIC analysis.h histogram.h histogram_analysis.h output.h
        gnuplot_output.h gnuplot_output.cpp series.h plot_labels.h plot.h
        contour_analysis.h)
target_link_libraries(analysis PUBLIC data PRIVATE gnuplot_iostream)
target_compile_options(analysis PRIVATE -Wall -Wextra -Wpedantic)