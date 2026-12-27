#pragma once

#include <cstddef>

namespace CANcer {
template <typename T>
class SpanShit {
    public:
        SpanShit(const T* ptr_to_data, const std::size_t span_size) : ptr_to_data_(ptr_to_data), span_size_(span_size) {}

        constexpr const T* begin() const {
            return ptr_to_data_;
        }

        constexpr const T* end() const {
            return ptr_to_data_ + span_size_;
        }

        [[nodiscard]] constexpr std::size_t size() const {
            return span_size_;
        }

        [[nodiscard]] constexpr bool empty() const {
            return span_size_ == 0;
        }

        constexpr const T& operator[](std::size_t index) const {
            return ptr_to_data_[index];
        }

    private:
        const T* ptr_to_data_;
        std::size_t span_size_;
    };
}