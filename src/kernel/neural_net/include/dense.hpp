#pragma once

#include "tensor.hpp"
#include <stddef.h>

struct dense_layer {
    tensor weights;
    tensor biases;

    dense_layer(size_t in_features, size_t out_features);
    ~dense_layer();

    dense_layer(const dense_layer&) = delete;
    dense_layer& operator=(const dense_layer&) = delete;
    dense_layer(dense_layer&&) noexcept = default;
    dense_layer& operator=(dense_layer&&) noexcept = default;

    void forward(tensor& out, const tensor& input) const;

    struct gradients {
        tensor d_weights;
        tensor d_biases;
        tensor d_input;

        void destroy() {
            d_weights.destroy();
            d_biases.destroy();
            d_input.destroy();
        }
    };

    gradients backward(const tensor& d_out, const tensor& input_cache) const;
};
