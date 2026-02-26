#pragma once

#include "tensor.hpp"
#include <vector>
#include <cstddef>

struct dataloader {
    tensor X;
    tensor Y;
    size_t batch_size;
    std::vector<size_t> indices;

    dataloader(tensor x_data, tensor y_data, size_t b_size);
    ~dataloader();

    dataloader(const dataloader&) = delete;
    dataloader& operator=(const dataloader&) = delete;
    dataloader(dataloader&&) noexcept = default;
    dataloader& operator=(dataloader&&) noexcept = default;

    void shuffle();
    size_t n_batches() const;
    void get_batch(tensor& batch_X, tensor& batch_Y, size_t batch_idx) const;
};
