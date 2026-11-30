#ifndef SPOC_COMPILER_MEMORY_H
#define SPOC_COMPILER_MEMORY_H

#include <stddef.h>
#include <stdint.h>

void *CompilerAlloc(size_t size);
void *CompilerArray(uint32_t count, size_t item_size);
void *GrowCompilerArray(void *array, uint32_t *capacity, size_t item_size);

#endif
