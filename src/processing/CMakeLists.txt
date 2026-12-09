add_library(processing INTERFACE fft.h filter.h mask.h cutoff_mask.h low_pass_mask.h high_pass_mask.h spectrum_conversion.h fourier_filter.h)
target_link_libraries(processing INTERFACE data)
