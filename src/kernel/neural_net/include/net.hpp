#pragma once

#include "dense.hpp"
#include "relu.hpp"
#include <stddef.h>

using activation_fn = void (*)(tensor& out, const tensor& x);

struct gradients_list {
    dense_layer::gradients* data = nullptr;
    size_t count = 0;

    gradients_list() = default;
    gradients_list(const gradients_list&) = delete;
    gradients_list& operator=(const gradients_list&) = delete;

    gradients_list(gradients_list&& other) noexcept
        : data(other.data), count(other.count) {
        other.data = nullptr;
        other.count = 0;
    }

    gradients_list& operator=(gradients_list&& other) noexcept {
        if (this != &other) {
            destroy();
            data = other.data;
            count = other.count;
            other.data = nullptr;
            other.count = 0;
        }
        return *this;
    }

    ~gradients_list() { destroy(); }

    void init(size_t n) {
        destroy();
        count = n;
        if (count > 0) {
            data = new dense_layer::gradients[count];
        }
    }

    void destroy() {
        if (data) {
            delete[] data;
            data = nullptr;
        }
        count = 0;
    }

    dense_layer::gradients& operator[](size_t i) { return data[i]; }
    const dense_layer::gradients& operator[](size_t i) const { return data[i]; }
};

struct forward_cache {
    void destroy() {}
};

struct forward_result {
    tensor prediction;
    forward_cache cache;

    forward_result() = default;
    forward_result(const forward_result&) = delete;
    forward_result& operator=(const forward_result&) = delete;
    forward_result(forward_result&&) noexcept = default;
    forward_result& operator=(forward_result&&) noexcept = default;

    void destroy() {
        prediction.destroy();
        cache.destroy();
    }
};

struct network {
    struct stage {
        dense_layer* layer;
        activation_fn activation;
    };

    stage* stages = nullptr;
    size_t stage_count = 0;
    size_t stage_capacity = 0;

    network() = default;
    ~network();

    network(const network&) = delete;
    network& operator=(const network&) = delete;
    network(network&& other) noexcept;
    network& operator=(network&& other) noexcept;

    void add(dense_layer layer, activation_fn act = nullptr);

    forward_result forward(const tensor& input) const;

    // Kept for API compatibility; prototype build does inference only.
    gradients_list backward(
        const tensor& d_loss, const forward_cache& cache) const;
};
