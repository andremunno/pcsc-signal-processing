add_library(processing INTERFACE fft.h filter.h mask.h low_pass_mask.h)
target_link_libraries(processing INTERFACE data)
