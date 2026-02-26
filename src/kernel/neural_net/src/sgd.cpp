#include "sgd.hpp"

void sgd::step(network& net, const std::vector<dense_layer::gradients>& grads) {
    for (size_t i = 0; i < net.stages.size(); ++i) {
        float* w  = net.stages[i].layer.weights.ptr();
        float* b  = net.stages[i].layer.biases.ptr();
        const float* dw = grads[i].d_weights.ptr();
        const float* db = grads[i].d_biases.ptr();

        for (int j = 0; j < net.stages[i].layer.weights.size(); ++j)
            w[j] -= learning_rate * dw[j];

        for (int j = 0; j < net.stages[i].layer.biases.size(); ++j)
            b[j] -= learning_rate * db[j];
    }
}
