#include "dataloader.hpp"
#include "rng.hpp"

dataloader::dataloader(tensor x_data, tensor y_data, size_t b_size)
    : X(static_cast<tensor&&>(x_data)),
      Y(static_cast<tensor&&>(y_data)),
      batch_size(b_size),
      indices(nullptr),
      indices_count((X.rows > 0) ? static_cast<size_t>(X.rows) : 0) {
    if (indices_count > 0) {
        indices = static_cast<size_t*>(TENSOR_MALLOC(indices_count * sizeof(size_t)));
        for (size_t i = 0; i < indices_count; ++i) {
            indices[i] = i;
        }
    }
}

dataloader::~dataloader() {
    if (indices) {
        TENSOR_FREE(indices);
        indices = nullptr;
    }
    indices_count = 0;
    batch_size = 0;
}

dataloader::dataloader(dataloader&& other) noexcept
    : X(static_cast<tensor&&>(other.X)),
      Y(static_cast<tensor&&>(other.Y)),
      batch_size(other.batch_size),
      indices(other.indices),
      indices_count(other.indices_count) {
    other.batch_size = 0;
    other.indices = nullptr;
    other.indices_count = 0;
}

dataloader& dataloader::operator=(dataloader&& other) noexcept {
    if (this != &other) {
        if (indices) {
            TENSOR_FREE(indices);
        }
        X = static_cast<tensor&&>(other.X);
        Y = static_cast<tensor&&>(other.Y);
        batch_size = other.batch_size;
        indices = other.indices;
        indices_count = other.indices_count;

        other.batch_size = 0;
        other.indices = nullptr;
        other.indices_count = 0;
    }
    return *this;
}

void dataloader::shuffle() {
    if (indices_count < 2) {
        return;
    }

    for (size_t i = indices_count - 1; i > 0; --i) {
        size_t j = static_cast<size_t>(rng_next_u32()) % (i + 1);
        size_t tmp = indices[i];
        indices[i] = indices[j];
        indices[j] = tmp;
    }
}

size_t dataloader::n_batches() const {
    if (batch_size == 0) {
        return 0;
    }
    return (indices_count + batch_size - 1) / batch_size;
}

void dataloader::get_batch(tensor& batch_X, tensor& batch_Y, size_t batch_idx) const {
    if (indices == nullptr || batch_size == 0) {
        batch_X.rows = 0;
        batch_Y.rows = 0;
        return;
    }

    size_t start_r = batch_idx * batch_size;
    size_t end_r = start_r + batch_size;
    if (end_r > indices_count) {
        end_r = indices_count;
    }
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
