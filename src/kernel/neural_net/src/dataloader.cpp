#include "dataloader.hpp"
#include "rng.hpp"
#include <algorithm>
#include <numeric>

dataloader::dataloader(tensor x_data, tensor y_data, size_t b_size)
    : X(std::move(x_data)), Y(std::move(y_data)), batch_size(b_size) {
    indices.resize(static_cast<size_t>(X.rows));
    std::iota(indices.begin(), indices.end(), 0);
}

dataloader::~dataloader() {
    X.destroy();
    Y.destroy();
}

void dataloader::shuffle() { std::ranges::shuffle(indices, global_rng()); }

size_t dataloader::n_batches() const {
    return (static_cast<size_t>(X.rows) + batch_size - 1) / batch_size;
}

void dataloader::get_batch(tensor& batch_X, tensor& batch_Y, size_t batch_idx) const {
    size_t start_r = batch_idx * batch_size;
    size_t end_r = std::min(start_r + batch_size, static_cast<size_t>(X.rows));
    size_t current_batch_size = end_r - start_r;

    int x_cols = X.cols;
    int y_cols = Y.cols;

    for (size_t i = 0; i < current_batch_size; ++i) {
        size_t orig_r = indices[start_r + i];

        for (int j = 0; j < x_cols; ++j)
            batch_X[static_cast<int>(i), j] = X[static_cast<int>(orig_r), j];

        for (int j = 0; j < y_cols; ++j)
            batch_Y[static_cast<int>(i), j] = Y[static_cast<int>(orig_r), j];
    }

    batch_X.rows = static_cast<int>(current_batch_size);
    batch_Y.rows = static_cast<int>(current_batch_size);
}
