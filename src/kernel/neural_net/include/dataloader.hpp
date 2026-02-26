#pragma once

#include "tensor.hpp"
#include <stddef.h>

struct dataloader {
    tensor X;
    tensor Y;
    size_t batch_size;
    size_t* indices;
    size_t indices_count;

    dataloader(tensor x_data, tensor y_data, size_t b_size);
    ~dataloader();

    dataloader(const dataloader&) = delete;
    dataloader& operator=(const dataloader&) = delete;
    dataloader(dataloader&& other) noexcept;
    dataloader& operator=(dataloader&& other) noexcept;

    void shuffle();
    size_t n_batches() const;
    void get_batch(tensor& batch_X, tensor& batch_Y, size_t batch_idx) const;
};
