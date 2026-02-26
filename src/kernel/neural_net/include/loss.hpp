#pragma once

#include "tensor.hpp"

float mse_forward(const tensor& predictions, const tensor& targets);
void mse_backward(tensor& out, const tensor& predictions, const tensor& targets);
