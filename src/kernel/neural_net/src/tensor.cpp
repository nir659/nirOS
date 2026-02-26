#include "tensor.hpp"

void add_inplace(tensor& a, const tensor& b) {
    for (int i = 0; i < a.size(); ++i)
        a.data[i] += b.data[i];
}

void mul_scalar_inplace(tensor& a, float s) {
    for (int i = 0; i < a.size(); ++i)
        a.data[i] *= s;
}

void add_out(tensor& out, const tensor& a, const tensor& b) {
    for (int i = 0; i < a.size(); ++i)
        out.data[i] = a.data[i] + b.data[i];
}

void mul_out(tensor& out, const tensor& a, const tensor& b) {
    for (int i = 0; i < a.size(); ++i)
        out.data[i] = a.data[i] * b.data[i];
}

void mul_scalar_out(tensor& out, const tensor& a, float s) {
    for (int i = 0; i < a.size(); ++i)
        out.data[i] = a.data[i] * s;
}

void matmul(tensor& out, const tensor& a, const tensor& b) {
    for (int i = 0; i < out.size(); ++i) out.data[i] = 0.0f;

    for (int i = 0; i < a.rows; ++i) {
        for (int k = 0; k < a.cols; ++k) {
            float a_ik = a[i, k];
            for (int j = 0; j < b.cols; ++j) {
                out[i, j] += a_ik * b[k, j];
            }
        }
    }
}

void transpose(tensor& out, const tensor& a) {
    for (int i = 0; i < a.rows; ++i) {
        for (int j = 0; j < a.cols; ++j) {
            out[j, i] = a[i, j];
        }
    }
}

void add_bias(tensor& z, const tensor& bias) {
    for (int i = 0; i < z.rows; ++i) {
        for (int j = 0; j < z.cols; ++j) {
            z[i, j] += bias[j];
        }
    }
}
