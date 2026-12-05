///@file
/// @brief Scalar concept: the element types accepted by Data

#ifndef PCSC_PROJECT_DATA_SCALAR_H_
#define PCSC_PROJECT_DATA_SCALAR_H_
#include <complex>
#include <concepts>
#include <type_traits>

namespace signal_processing {
/// @brief Satisfied by real floating point types and complex numbers built on
/// them.
///
/// Accepts float, double, long double, and std::complex of each. Used to
/// constrain Data, so the same container holds real signals and complex
/// spectra, while rejecting integers and other types at compile time.
///
/// @tparam T Type to check
template <typename T>
concept Scalar =
    std::floating_point<T> or std::is_same_v<T, std::complex<float>> or
    std::is_same_v<T, std::complex<double>> or
    std::is_same_v<T, std::complex<long double>>;
}  // namespace signal_processing

#endif  // PCSC_PROJECT_DATA_SCALAR_H_
