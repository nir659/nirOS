#pragma once
#include <stddef.h>

void setup_heap();
void* kmalloc (size_t size);
void kfree (void *ptr);
void heap_dump(void);
size_t heap_total_free(void);
size_t heap_largest_free(void);
size_t heap_capacity(void);
