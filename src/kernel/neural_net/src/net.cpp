#include "net.hpp"

network::~network() {
    if (stages) {
        for (size_t i = 0; i < stage_count; ++i) {
            delete stages[i].layer;
        }
        TENSOR_FREE(stages);
        stages = nullptr;
    }
    stage_count = 0;
    stage_capacity = 0;
}

network::network(network&& other) noexcept
    : stages(other.stages),
      stage_count(other.stage_count),
      stage_capacity(other.stage_capacity) {
    other.stages = nullptr;
    other.stage_count = 0;
    other.stage_capacity = 0;
}

network& network::operator=(network&& other) noexcept {
    if (this != &other) {
        this->~network();
        stages = other.stages;
        stage_count = other.stage_count;
        stage_capacity = other.stage_capacity;
        other.stages = nullptr;
        other.stage_count = 0;
        other.stage_capacity = 0;
    }
    return *this;
}

void network::add(dense_layer layer, activation_fn act) {
    if (stage_count == stage_capacity) {
        size_t new_capacity = (stage_capacity == 0) ? 4 : stage_capacity * 2;
        stage* new_stages = static_cast<stage*>(TENSOR_MALLOC(sizeof(stage) * new_capacity));
        if (new_stages == nullptr) {
            return;
        }
        for (size_t i = 0; i < stage_count; ++i) {
            new_stages[i] = stages[i];
        }
        if (stages) {
            TENSOR_FREE(stages);
        }
        stages = new_stages;
        stage_capacity = new_capacity;
    }

    dense_layer* owned_layer = new dense_layer(static_cast<dense_layer&&>(layer));
    stages[stage_count].layer = owned_layer;
    stages[stage_count].activation = act;
    ++stage_count;
}

forward_result network::forward(const tensor& input) const {
    tensor x;
    x.init(input.rows, input.cols);
    x.copy_from(input);

    for (size_t i = 0; i < stage_count; ++i) {
        tensor z;
        z.init(x.rows, stages[i].layer->weights.cols);
        stages[i].layer->forward(z, x);
        x.destroy();

        if (stages[i].activation) {
            tensor activated;
            activated.init(z.rows, z.cols);
            stages[i].activation(activated, z);
            z.destroy();
            x = static_cast<tensor&&>(activated);
        } else {
            x = static_cast<tensor&&>(z);
        }
    }

    forward_result result;
    result.prediction = static_cast<tensor&&>(x);
    return result;
}

gradients_list network::backward(
    const tensor& d_loss, const forward_cache& cache) const {
    (void)d_loss;
    (void)cache;
    return gradients_list{};
}
