#include "rng.hpp"
#include <kernel/libc/math.h>

static uint32_t g_rng_state = 0xA341316Cu;
static int g_has_spare_normal = 0;
static float g_spare_normal = 0.0f;

void set_seed(unsigned int seed) {
    g_rng_state = (seed == 0U) ? 0x6D2B79F5U : seed;
    g_has_spare_normal = 0;
}

uint32_t rng_next_u32() {
    uint32_t x = g_rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rng_state = x;
    return x;
}

static float rng_uniform_01() {
    return ((float)rng_next_u32() + 1.0f) / 4294967296.0f;
}

float rng_uniform(float min_value, float max_value) {
    return min_value + (max_value - min_value) * rng_uniform_01();
}

float rng_normal(float mean, float stddev) {
    if (g_has_spare_normal) {
        g_has_spare_normal = 0;
        return mean + stddev * g_spare_normal;
    }

    float u = 0.0f;
    float v = 0.0f;
    float s = 0.0f;

    do {
        u = 2.0f * rng_uniform_01() - 1.0f;
        v = 2.0f * rng_uniform_01() - 1.0f;
        s = u * u + v * v;
    } while (s <= 0.0f || s >= 1.0f);

    float scale = sqrtf((-2.0f * logf(s)) / s);
    g_spare_normal = v * scale;
    g_has_spare_normal = 1;

    return mean + stddev * (u * scale);
}
