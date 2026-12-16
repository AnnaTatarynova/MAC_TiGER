#pragma once
#include <array>
#include <cstdint>
#include <cstddef>

// Coefficients in ascending degree. Conversion to uint8_t reduces modulo 256.
template<std::size_t N>
using Poly = std::array<std::uint8_t, N>;

template<std::size_t N>
Poly<N> multiply(const Poly<N>& a, const Poly<N>& b) {
    Poly<N> result{};
    for (std::size_t i = 0; i < N; ++i) {
        for (std::size_t j = 0; j < N; ++j) {
            const auto degree = i + j;
            const int product = int(a[i]) * int(b[j]);
            // X^N = -1, so terms of degree >= N change sign.
            const auto k = degree % N;
            result[k] = static_cast<std::uint8_t>(
                result[k] + (degree < N ? product : -product));
        }
    }
    return result;
}
