#include "math.h"

static float absf(float x) {
    return x < 0.0f ? -x : x;
}

float sqrtf(float x) {
    if (x <= 0.0f) {
        return 0.0f;
    }

    float guess = x > 1.0f ? x : 1.0f;
    for (int i = 0; i < 16; ++i) {
        guess = 0.5f * (guess + x / guess);
    }
    return guess;
}

float expf(float x) {
    if (x > 20.0f) {
        x = 20.0f;
    } else if (x < -20.0f) {
        x = -20.0f;
    }

    float term = 1.0f;
    float sum = 1.0f;
    for (int i = 1; i <= 12; ++i) {
        term *= x / (float)i;
        sum += term;
    }
    return sum;
}

float logf(float x) {
    if (x <= 0.0f) {
        return -3.402823e+38f;
    }

    int k = 0;
    while (x > 2.0f) {
        x *= 0.5f;
        ++k;
    }
    while (x < 1.0f) {
        x *= 2.0f;
        --k;
    }

    float y = (x - 1.0f) / (x + 1.0f);
    float y2 = y * y;
    float term = y;
    float sum = 0.0f;

    for (int n = 1; n <= 15; n += 2) {
        sum += term / (float)n;
        term *= y2;
    }

    return 2.0f * sum + (float)k * 0.69314718056f;
}

float powf(float base, float exponent) {
    if (base <= 0.0f) {
        return 0.0f;
    }

    if (absf(exponent) < 0.000001f) {
        return 1.0f;
    }

    return expf(exponent * logf(base));
}
