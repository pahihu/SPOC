#include "CompilerSets.h"
#include "CompilerMemory.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

static size_t WordCount(const tSet *set)
{
    return (size_t)set->limit / 32 + 1;
}

static uint32_t ElementMask(int element)
{
    return UINT32_C(1) << (element % 32);
}

void MakeSet(tSet *set, int limit)
{
    assert(limit >= 0);
    set->limit = limit;
    set->first = limit;
    set->last = 0;
    size_t words = WordCount(set);
    set->words = CompilerArray(words, sizeof(*set->words));
    memset(set->words, 0, words * sizeof(*set->words));
}

void ReleaseSet(tSet *set)
{
    free(set->words);
    set->words = NULL;
}

void Assign(tSet *dest, const tSet *source)
{
    assert(dest->limit == source->limit);
    memmove(dest->words, source->words, WordCount(dest) * sizeof(*dest->words));
    dest->first = source->first;
    dest->last = source->last;
}

void Union(tSet *dest, const tSet *source)
{
    assert(dest->limit == source->limit);
    for (size_t i = 0; i < WordCount(dest); ++i)
        dest->words[i] |= source->words[i];
    if (source->first < dest->first)
        dest->first = source->first;
    if (source->last > dest->last)
        dest->last = source->last;
}

void Intersection(tSet *dest, const tSet *source)
{
    assert(dest->limit == source->limit);
    for (size_t i = 0; i < WordCount(dest); ++i)
        dest->words[i] &= source->words[i];
    if (source->first > dest->first)
        dest->first = source->first;
    if (source->last < dest->last)
        dest->last = source->last;
}

void Include(tSet *set, int element)
{
    assert(element >= 0 && element <= set->limit);
    set->words[element / 32] |= ElementMask(element);
    if (element < set->first)
        set->first = element;
    if (element > set->last)
        set->last = element;
}

void Exclude(tSet *set, int element)
{
    assert(element >= 0 && element <= set->limit);
    set->words[element / 32] &= ~ElementMask(element);
    if (element == set->first && element < set->limit)
        ++set->first;
    if (element == set->last && element > 0)
        --set->last;
}

bool IsElement(int element, const tSet *set)
{
    return element >= 0 && element <= set->limit &&
           (set->words[element / 32] & ElementMask(element)) != 0;
}

bool IsDisjoint(const tSet *a, const tSet *b)
{
    size_t count = WordCount(a->limit < b->limit ? a : b);
    for (size_t i = 0; i < count; ++i)
        if (a->words[i] & b->words[i])
            return false;
    return true;
}

bool IsEqual(const tSet *a, const tSet *b)
{
    return a->limit == b->limit &&
           memcmp(a->words, b->words, WordCount(a) * sizeof(*a->words)) == 0;
}

bool IsEmpty(const tSet *set)
{
    for (size_t i = 0; i < WordCount(set); ++i)
        if (set->words[i])
            return false;
    return true;
}

int Size(const tSet *set)
{
    return set->limit;
}

int Card(const tSet *set)
{
    int count = 0;
    for (size_t i = 0; i < WordCount(set); ++i)
        for (uint32_t word = set->words[i]; word; word &= word - 1)
            ++count;
    return count;
}

int Minimum(tSet *set)
{
    for (int i = set->first; i <= set->last; ++i) {
        if (IsElement(i, set)) {
            set->first = i;
            return i;
        }
    }
    return 0;
}

int Maximum(tSet *set)
{
    for (int i = set->last; i >= set->first; --i) {
        if (IsElement(i, set)) {
            set->last = i;
            return i;
        }
    }
    return 0;
}

void WriteSet(FILE *file, tSet *set)
{
    fputc('{', file);
    int last = Maximum(set);
    for (int i = Minimum(set); i <= last; ++i)
        if (IsElement(i, set))
            fprintf(file, " %d", i);
    fputc('}', file);
}
