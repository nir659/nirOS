#pragma once

#include "embedded_shim.hpp"
#include <kernel/libc/string.h>

struct tensor {
    float* data = nullptr;
    int rows = 0;
    int cols = 0;

    tensor() = default;
    tensor(int r, int c, float fill = 0.0f) { init(r, c, fill); }
    ~tensor() { destroy(); }

    tensor(const tensor&) = delete;
    tensor& operator=(const tensor&) = delete;

    tensor(tensor&& other) noexcept
        : data(other.data), rows(other.rows), cols(other.cols) {
        other.data = nullptr;
        other.rows = 0;
        other.cols = 0;
    }

    tensor& operator=(tensor&& other) noexcept {
        if (this != &other) {
            destroy();
            data = other.data;
            rows = other.rows;
            cols = other.cols;
            other.data = nullptr;
            other.rows = 0;
            other.cols = 0;
        }
        return *this;
    }

    void init(int r, int c, float fill = 0.0f) {
        destroy();
        rows = r;
        cols = c;
        data = static_cast<float*>(TENSOR_MALLOC(r * c * sizeof(float)));
        for (int i = 0; i < r * c; ++i) data[i] = fill;
    }

    void destroy() {
        if (data) { TENSOR_FREE(data); data = nullptr; }
        rows = 0;
        cols = 0;
    }

    void copy_from(const tensor& src) {
        memcpy(data, src.data, src.rows * src.cols * sizeof(float));
        rows = src.rows;
        cols = src.cols;
    }

    int size() const { return rows * cols; }
    bool empty() const { return data == nullptr; }

    float* ptr() { return data; }
    const float* ptr() const { return data; }

    float& operator[](int i) { return data[i]; }
    float  operator[](int i) const { return data[i]; }

    float& operator[](int r, int c) { return data[r * cols + c]; }
    float  operator[](int r, int c) const { return data[r * cols + c]; }
};

void add_inplace(tensor& a, const tensor& b);
void mul_scalar_inplace(tensor& a, float s);
void add_out(tensor& out, const tensor& a, const tensor& b);
void mul_out(tensor& out, const tensor& a, const tensor& b);
void mul_scalar_out(tensor& out, const tensor& a, float s);

void matmul(tensor& out, const tensor& a, const tensor& b);
void transpose(tensor& out, const tensor& a);
void add_bias(tensor& z, const tensor& bias);
