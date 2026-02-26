#pragma once

#ifdef KERNEL_MODE
    #include <kernel/libc/stdlib.h>
    #include <kernel/libc/stdio.h>
    #include <kernel/libc/math.h>
    #define PRINTF printf
    #define TENSOR_MALLOC(n) malloc(n)
    #define TENSOR_FREE(p)   free(p)
#else
    #include <cstdio>
    #include <cstdlib>
    #include <cmath>
    #define PRINTF std::printf
    #define TENSOR_MALLOC(n) std::malloc(n)
    #define TENSOR_FREE(p)   std::free(p)
#endif
