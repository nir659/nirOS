#include "net.hpp"
#include "rng.hpp"
#include "csv.hpp"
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

static void fill_fallback_input(tensor& input) {
    input[0, 0] = 0.2f;
    input[0, 1] = -0.1f;
    input[0, 2] = 0.8f;
    input[0, 3] = 0.4f;
}

// Returns 1 if CSV input was used, 0 if fallback input was used.
static int prepare_input(tensor& input, int requested_row, int verbose) {
    tensor csv_input = load_csv("/nn_input.csv", 1);
    int used_csv = 0;

    if (csv_input.rows > 0 && csv_input.cols >= 4) {
        int selected_row = (requested_row < 0) ? 0 : requested_row;
        if (selected_row >= csv_input.rows) {
            if (verbose) {
                printf("NN: requested row %d out of range (rows=%d), using row 0\n",
                       requested_row, csv_input.rows);
            }
            selected_row = 0;
        } else if (verbose) {
            printf("NN: using /nn_input.csv row %d (normalized)\n", selected_row);
        }

        input[0, 0] = csv_input[selected_row, 0];
        input[0, 1] = csv_input[selected_row, 1];
        input[0, 2] = csv_input[selected_row, 2];
        input[0, 3] = csv_input[selected_row, 3];
        used_csv = 1;
    } else {
        fill_fallback_input(input);
        if (verbose) {
            printf("NN: /nn_input.csv missing/invalid, using fallback input\n");
        }
    }

    csv_input.destroy();
    return used_csv;
}

static int run_inference_impl(int requested_row, int verbose, float* out0, float* out1) {
    set_seed(42);

    network net;
    net.add(dense_layer(4, 6), relu);
    net.add(dense_layer(6, 2), nullptr);

    tensor input;
    input.init(1, 4);
    int used_csv = prepare_input(input, requested_row, verbose);

    forward_result result = net.forward(input);

    if (result.prediction.rows > 0 && result.prediction.cols >= 2) {
        float v0 = result.prediction[0, 0];
        float v1 = result.prediction[0, 1];
        if (out0) *out0 = v0;
        if (out1) *out1 = v1;

        if (verbose) {
            print_fixed3("NN: output[0]", v0);
            print_fixed3("NN: output[1]", v1);
        }
    } else {
        if (out0) *out0 = 0.0f;
        if (out1) *out1 = 0.0f;
    }

    result.destroy();
    input.destroy();
    return used_csv;
}

extern "C" void run_inference() {
    printf("NN: prototype inference started\n");
    run_inference_impl(0, 1, nullptr, nullptr);
    printf("NN: prototype inference done\n");
}

extern "C" void run_inference_quiet() {
    run_inference_impl(0, 0, nullptr, nullptr);
}

extern "C" void run_inference_row(int row_index) {
    printf("NN: prototype inference started (row %d)\n", row_index);
    run_inference_impl(row_index, 1, nullptr, nullptr);
    printf("NN: prototype inference done\n");
}

extern "C" int run_inference_selftest() {
    float out0 = 0.0f;
    float out1 = 0.0f;

    int used_csv = run_inference_impl(0, 0, &out0, &out1);
    int m0 = (int)(out0 * 1000.0f);
    int m1 = (int)(out1 * 1000.0f);

    int pass = used_csv &&
               (m0 >= -30 && m0 <= 0) &&
               (m1 >= -220 && m1 <= -130);

    printf("NNTEST: source = %s\n", used_csv ? "csv" : "fallback");
    print_fixed3("NNTEST: output[0]", out0);
    print_fixed3("NNTEST: output[1]", out1);
    printf("NNTEST: expected output[0] in [-0.030, 0.000]\n");
    printf("NNTEST: expected output[1] in [-0.220, -0.130]\n");
    printf("NNTEST: %s\n", pass ? "PASS" : "FAIL");

    return pass ? 1 : 0;
}
