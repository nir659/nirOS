#pragma once

#include "dense.hpp"
#include "relu.hpp"
#include <vector>

using activation_fn = void (*)(tensor& out, const tensor& x);

struct forward_cache {
    std::vector<tensor> inputs;
    std::vector<tensor> zs;

    void destroy() {
        for (auto& t : inputs) t.destroy();
        for (auto& t : zs) t.destroy();
        inputs.clear();
        zs.clear();
    }
};

struct forward_result {
    tensor prediction;
    forward_cache cache;

    void destroy() {
        prediction.destroy();
        cache.destroy();
    }
};

struct network {
    struct stage {
        dense_layer layer;
        activation_fn activation;
    };

    std::vector<stage> stages;

    void add(dense_layer layer, activation_fn act = nullptr);

    forward_result forward(const tensor& input) const;

    std::vector<dense_layer::gradients> backward(
        const tensor& d_loss, const forward_cache& cache) const;
};
