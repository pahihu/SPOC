#include "ffi_native.hdr"

void native_scale(int32_t factor, intptr_t count, int32_t *values, int32_t *result)
{
    *result = 0;
    for (intptr_t i = 0; i < count; ++i) {
        values[i] *= factor;
        *result += values[i];
    }
}
