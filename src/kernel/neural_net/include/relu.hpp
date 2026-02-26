#pragma once

#include "tensor.hpp"

void relu(tensor& out, const tensor& x);
void relu_backward(tensor& out, const tensor& d_out, const tensor& input_cache);
