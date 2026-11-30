#include "CompilerStrings.h"
#include "CompilerMemory.h"

#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct CompilerString {
    size_t length;
    char text[];
};

typedef struct {
    tStringRef string;
    tIdent next;
} IdentEntry;

enum { BucketCount = 1024 };
static tIdent buckets[BucketCount];
static IdentEntry *idents;
static uint32_t ident_capacity;
static tIdent last_ident;

tStringRef PutString(const char *text, size_t length)
{
    if (length > SIZE_MAX - sizeof(struct CompilerString) - 1) {
        fputs("Fatal: compiler string is too long\n", stderr);
        exit(EXIT_FAILURE);
    }

    /* The scanner and AST retain these references for one compilation. */
    struct CompilerString *string = CompilerAlloc(sizeof(*string) + length + 1);
    string->length = length;
    memcpy(string->text, text, length);
    string->text[length] = '\0';
    return string;
}

size_t LengthSt(tStringRef string)
{
    return string->length;
}

void StGetString(tStringRef string, char *buffer)
{
    memcpy(buffer, string->text, string->length + 1);
}

void WriteString(FILE *file, tStringRef string)
{
    fputs(string->text, file);
}

static size_t IdentBucket(const char *text, size_t length)
{
    uint32_t hash = UINT32_C(2166136261);
    for (size_t i = 0; i < length; ++i)
        hash = (hash ^ (unsigned char)text[i]) * UINT32_C(16777619);
    return hash % BucketCount;
}

void InitIdents(void)
{
    memset(buckets, 0, sizeof(buckets));
    last_ident = 0;
    MakeIdent("", 0);
}

tIdent MakeIdent(const char *text, size_t length)
{
    size_t bucket = IdentBucket(text, length);
    for (tIdent ident = buckets[bucket]; ident != 0; ident = idents[ident].next) {
        tStringRef string = idents[ident].string;
        if (string->length == length && memcmp(string->text, text, length) == 0)
            return ident;
    }

    if (last_ident == SHRT_MAX) {
        fputs("Fatal: too many compiler identifiers\n", stderr);
        exit(EXIT_FAILURE);
    }

    ++last_ident;
    if ((uint32_t)last_ident >= ident_capacity)
        idents = GrowCompilerArray(idents, &ident_capacity, sizeof(*idents));

    idents[last_ident] = (IdentEntry){PutString(text, length), buckets[bucket]};
    buckets[bucket] = last_ident;
    return last_ident;
}

tStringRef GetStringRef(tIdent ident)
{
    return idents[ident].string;
}

void GetString(tIdent ident, char *buffer)
{
    StGetString(GetStringRef(ident), buffer);
}

void WriteIdent(FILE *file, tIdent ident)
{
    WriteString(file, GetStringRef(ident));
}
