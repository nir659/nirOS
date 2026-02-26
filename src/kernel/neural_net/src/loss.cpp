#include "loss.hpp"

float mse_forward(const tensor& predictions, const tensor& targets) {
    float sum = 0.0f;
    for (int i = 0; i < predictions.size(); ++i) {
        float diff = predictions.data[i] - targets.data[i];
        sum += diff * diff;
    }
    return sum / static_cast<float>(predictions.size());
}

void mse_backward(tensor& out, const tensor& predictions, const tensor& targets) {
    float scale = 2.0f / static_cast<float>(predictions.size());
    for (int i = 0; i < predictions.size(); ++i)
        out.data[i] = (predictions.data[i] - targets.data[i]) * scale;
}
