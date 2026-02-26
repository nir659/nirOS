#include "net.hpp"

void network::add(dense_layer layer, activation_fn act) {
    stages.push_back({std::move(layer), act});
}

forward_result network::forward(const tensor& input) const {
    forward_cache cache;
    cache.inputs.resize(stages.size());
    cache.zs.resize(stages.size());

    tensor x;
    x.init(input.rows, input.cols);
    x.copy_from(input);

    for (size_t i = 0; i < stages.size(); ++i) {
        cache.inputs[i] = std::move(x);

        tensor z;
        z.init(cache.inputs[i].rows, stages[i].layer.weights.cols);
        stages[i].layer.forward(z, cache.inputs[i]);

        if (stages[i].activation) {
            tensor activated;
            activated.init(z.rows, z.cols);
            stages[i].activation(activated, z);
            cache.zs[i] = std::move(z);
            x = std::move(activated);
        } else {
            tensor z_copy;
            z_copy.init(z.rows, z.cols);
            z_copy.copy_from(z);
            cache.zs[i] = std::move(z_copy);
            x = std::move(z);
        }
    }

    return {std::move(x), std::move(cache)};
}

std::vector<dense_layer::gradients> network::backward(
    const tensor& d_loss, const forward_cache& cache) const {

    std::vector<dense_layer::gradients> all_grads(stages.size());

    tensor d;
    d.init(d_loss.rows, d_loss.cols);
    d.copy_from(d_loss);

    for (size_t i = stages.size(); i-- > 0;) {
        if (stages[i].activation) {
            tensor d_act;
            d_act.init(d.rows, d.cols);
            relu_backward(d_act, d, cache.zs[i]);
            d.destroy();
            d = std::move(d_act);
        }

        all_grads[i] = stages[i].layer.backward(d, cache.inputs[i]);
        d.destroy();

        if (i > 0) {
            d = std::move(all_grads[i].d_input);
            all_grads[i].d_input = tensor{};
        } else {
            all_grads[i].d_input.destroy();
        }
    }

    return all_grads;
}
