/// @file
/// @brief Data class

#ifndef PCSC_PROJECT_DATA_H_
#define PCSC_PROJECT_DATA_H_
#include <vector>
#include <array>
#include <cstddef>
#include <span>

namespace signal_processing {
    /**
 * @tparam T : type of the entries of the data (couplex double, double, float, etc)
 * @tparam N : number of dimensions
 * The data type is what most of the algorithms take as input and give back as output.
 * It is a flattened version of the original object.
 * Ex: make the image a rank 3 Tensor
 */
    template <typename T, std::size_t N> class Data {
    private:
        std::vector<T> data_;
        std::array<std::size_t, N> shape_;
        std::size_t FlatIndex(std::array<std::size_t, N> index) const {
            std::size_t position = 0;
            for (std::size_t j =0; j<N; j++) {
                std::size_t adder = 1;
                for (std::size_t k =j+1; k<N; k++) {
                    adder *= shape_[k];
                }
                position += (adder*index[j]);
            }
            return position;
        }
    public:
        explicit Data(std::array<std::size_t , N> shape) {
            shape_ = shape;
            std::size_t num_element = 1;
            for (std::size_t i =0; i<N; i++) {
                num_element *= shape_[i];
            }
            data_.resize(num_element);
        }

        T& operator()(std::array<std::size_t, N> index) {
            return data_[FlatIndex(index)];
        }

        const T& operator()(std::array<std::size_t, N> index) const {
            return data_[FlatIndex(index)];
        }

        const std::array<std::size_t, N>& shape() const {
            return shape_;
        }

        std::size_t size() const {
            return data_.size();
        }

        std::span<T> values() {
            return std::span<T>(data_);
        }

        std::span<const T> values() const {
            return std::span<const T> (data_);
        }

        std::span<T> Line(std::array<std::size_t, N-1> index) {
            std::array<std::size_t, N> full_index{};
            for (std::size_t i = 0; i<N-1; i++) {
                full_index[i] = index[i];
            }
            std::size_t start = FlatIndex(full_index);
            return values().subspan(start , shape_[N-1]);
        }

        std::span<T> Line(std::array<std::size_t, N-1> index) const {
            std::array<std::size_t, N> full_index{};
            for (std::size_t i = 0; i<N-1; i++) {
                full_index[i] = index[i];
            }
            std::size_t start = FlatIndex(full_index);
            return values().subspan(start , shape_[N-1]);
        }

        auto begin() {
            return data_.begin();
        }

        auto end() {
            return data_.end();
        }

        auto begin() const {
            return data_.begin();
        }

        auto end() const {
            return data_.end();
        }
    };
}
#endif //PCSC_PROJECT_DATA_H_

