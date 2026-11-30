#include "CompilerMemory.h"

#include <stdio.h>
#include <stdlib.h>

static void AllocationFailed(void)
{
    fputs("Fatal: compiler allocation failed\n", stderr);
    exit(EXIT_FAILURE);
}

static size_t ArraySize(uint32_t count, size_t item_size)
{
    if (item_size == 0 || count > SIZE_MAX / item_size)
        AllocationFailed();
    return count * item_size;
}

void *CompilerAlloc(size_t size)
{
    void *result = malloc(size ? size : 1);
    if (!result)
        AllocationFailed();
    return result;
}

void *CompilerArray(uint32_t count, size_t item_size)
{
    return CompilerAlloc(ArraySize(count, item_size));
}

void *GrowCompilerArray(void *array, uint32_t *capacity, size_t item_size)
{
    if (*capacity > UINT32_MAX / 2)
        AllocationFailed();

    uint32_t count = *capacity ? *capacity * 2 : 32;
    void *result = realloc(array, ArraySize(count, item_size));
    if (!result)
        AllocationFailed();

    *capacity = count;
    return result;
}
