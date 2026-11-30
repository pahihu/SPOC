#ifndef SPOC_COMPILER_TYPES_H
#define SPOC_COMPILER_TYPES_H

/* Keep the existing tree and scanner field types for the compiler passes. */
#ifndef bool
#define bool char
#endif
#ifndef false
#define false 0
#define true 1
#endif

#endif
