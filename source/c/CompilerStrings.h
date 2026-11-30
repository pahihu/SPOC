#ifndef SPOC_COMPILER_STRINGS_H
#define SPOC_COMPILER_STRINGS_H

#include <stddef.h>
#include <stdio.h>

#include "CompilerTypes.h"

typedef const struct CompilerString *tStringRef;
typedef short tIdent;
enum { NoIdent = 1 };

tStringRef PutString(const char *text, size_t length);
size_t LengthSt(tStringRef string);
void StGetString(tStringRef string, char *buffer);
void WriteString(FILE *file, tStringRef string);

void InitIdents(void);
tIdent MakeIdent(const char *text, size_t length);
tStringRef GetStringRef(tIdent ident);
void GetString(tIdent ident, char *buffer);
void WriteIdent(FILE *file, tIdent ident);

#endif
