#include "dense.hpp"
#include "rng.hpp"
#include <cmath>
#include <random>

dense_layer::dense_layer(size_t in_features, size_t out_features) {
    weights.init(static_cast<int>(in_features), static_cast<int>(out_features));
    biases.init(1, static_cast<int>(out_features), 0.0f);

    float limit = std::sqrt(6.0f / static_cast<float>(in_features + out_features));
    std::uniform_real_distribution<float> dist(-limit, limit);

    for (int i = 0; i < weights.size(); ++i) {
        weights.data[i] = dist(global_rng());
    }
}

dense_layer::~dense_layer() {
    weights.destroy();
    biases.destroy();
}

void dense_layer::forward(tensor& out, const tensor& input) const {
    matmul(out, input, weights);
    add_bias(out, biases);
}

dense_layer::gradients dense_layer::backward(
    const tensor& d_out, const tensor& input_cache) const {

    gradients grads;

    tensor input_T;
    input_T.init(input_cache.cols, input_cache.rows);
    transpose(input_T, input_cache);

    grads.d_weights.init(weights.rows, weights.cols);
    matmul(grads.d_weights, input_T, d_out);
    input_T.destroy();

    grads.d_biases.init(1, d_out.cols, 0.0f);
    for (int i = 0; i < d_out.rows; ++i) {
        for (int j = 0; j < d_out.cols; ++j) {
            grads.d_biases[j] += d_out[i, j];
        }
    }

    tensor weights_T;
    weights_T.init(weights.cols, weights.rows);
    transpose(weights_T, weights);

    grads.d_input.init(d_out.rows, weights.rows);
    matmul(grads.d_input, d_out, weights_T);
    weights_T.destroy();

    return grads;
}
