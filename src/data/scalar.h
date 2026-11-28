///@file 

#ifndef PCSC_PROJECT_DATA_SCALAR_H_
#define PCSC_PROJECT_DATA_SCALAR_H_
#include <complex>
#include <concepts>
#include <type_traits>

namespace signal_processing {
template <typename T>
concept Scalar =
    std::floating_point<T> or std::is_same_v<T, std::complex<float>> or
    std::is_same_v<T, std::complex<double>> or
    std::is_same_v<T, std::complex<long double>>;
}

#endif  // PCSC_PROJECT_DATA_SCALAR_H_
