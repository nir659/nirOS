#include "relu.hpp"

void relu(tensor& out, const tensor& x) {
    for (int i = 0; i < x.size(); ++i)
        out.data[i] = (x.data[i] > 0.0f) ? x.data[i] : 0.0f;
}

void relu_backward(tensor& out, const tensor& d_out, const tensor& input_cache) {
    for (int i = 0; i < d_out.size(); ++i)
        out.data[i] = d_out.data[i] * ((input_cache.data[i] > 0.0f) ? 1.0f : 0.0f);
}
