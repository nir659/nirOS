#include "net.hpp"
#include "rng.hpp"
#include <kernel/libc/stdio.h>

static void print_fixed3(const char* label, float v) {
    int scaled = (int)(v * 1000.0f);
    int negative = (scaled < 0);
    if (scaled < 0) {
        scaled = -scaled;
    }

    int whole = scaled / 1000;
    int frac = scaled % 1000;
    int d2 = frac / 100;
    int d1 = (frac / 10) % 10;
    int d0 = frac % 10;

    if (negative) {
        printf("%s = -%d.%d%d%d\n", label, whole, d2, d1, d0);
    } else {
        printf("%s = %d.%d%d%d\n", label, whole, d2, d1, d0);
    }
}

extern "C" void run_inference() {
    printf("NN: prototype inference started\n");

    // Minimal prototype: one random-initialized 4->6->2 MLP, one sample.
    set_seed(42);

    network net;
    net.add(dense_layer(4, 6), relu);
    net.add(dense_layer(6, 2), nullptr);

    tensor input;
    input.init(1, 4);
    input[0, 0] = 0.2f;
    input[0, 1] = -0.1f;
    input[0, 2] = 0.8f;
    input[0, 3] = 0.4f;

    forward_result result = net.forward(input);

    if (result.prediction.rows > 0 && result.prediction.cols >= 2) {
        print_fixed3("NN: output[0]", result.prediction[0, 0]);
        print_fixed3("NN: output[1]", result.prediction[0, 1]);
    }

    result.destroy();
    input.destroy();
    printf("NN: prototype inference done\n");
}
