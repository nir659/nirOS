#pragma once

#include <stdint.h>

void set_seed(unsigned int seed);
uint32_t rng_next_u32();
float rng_uniform(float min_value, float max_value);
float rng_normal(float mean, float stddev);
