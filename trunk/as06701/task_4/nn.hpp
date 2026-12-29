#pragma once
#include <array>
#include <cmath>
#include <cstddef>

namespace nn {

    constexpr size_t IN = 5, H1 = 16, H2 = 16, OUT = 4;
    constexpr size_t W_SIZE = IN*H1 + H1 + H1*H2 + H2 + H2*OUT + OUT;

    constexpr float TARGET_TEMP = 22.0f;
    constexpr float NORM_SCALE  = 10.0f;

    using Input   = std::array<float, IN>;
    using Output  = std::array<float, OUT>;
    using Weights = std::array<float, W_SIZE>;

    inline Output forward(const Input& in, const Weights& w) {
        const float* W1 = w.data();
        const float* b1 = W1 + IN*H1;
        const float* W2 = b1 + H1;
        const float* b2 = W2 + H1*H2;
        const float* W3 = b2 + H2;
        const float* b3 = W3 + H2*OUT;

        std::array<float, H1> h1{};
        for (size_t i = 0; i < H1; ++i) {
            float s = b1[i];
            for (size_t j = 0; j < IN; ++j) s += W1[i*IN + j] * in[j];
            h1[i] = s > 0.0f ? s : 0.0f;
        }

        std::array<float, H2> h2{};
        for (size_t i = 0; i < H2; ++i) {
            float s = b2[i];
            for (size_t j = 0; j < H1; ++j) s += W2[i*H1 + j] * h1[j];
            h2[i] = s > 0.0f ? s : 0.0f;
        }

        Output out;
        for (size_t i = 0; i < OUT; ++i) {
            float s = b3[i];
            for (size_t j = 0; j < H2; ++j) s += W3[i*H2 + j] * h2[j];
            out[i] = 1.0f / (1.0f + std::exp(-s));
        }
        return out;
    }

    inline Output predict(const std::array<float, IN>& temps_celsius, const Weights& w) {
        Input in;
        for (size_t i = 0; i < IN; ++i)
            in[i] = (temps_celsius[i] - TARGET_TEMP) / NORM_SCALE;
        return forward(in, w);
    }

} // namespace nn
