#ifndef SPOC_COMPILER_SETS_H
#define SPOC_COMPILER_SETS_H

#include <stdint.h>
#include <stdio.h>

#include "CompilerTypes.h"

/* A set owns its words and has an inclusive maximum element. */
typedef struct {
    uint32_t *words;
    int limit;
    int first;
    int last;
} tSet;

void MakeSet(tSet *set, int limit);
void ReleaseSet(tSet *set);
void Assign(tSet *dest, const tSet *source);
void Union(tSet *dest, const tSet *source);
void Intersection(tSet *dest, const tSet *source);
void Include(tSet *set, int element);
void Exclude(tSet *set, int element);
bool IsElement(int element, const tSet *set);
bool IsDisjoint(const tSet *a, const tSet *b);
bool IsEqual(const tSet *a, const tSet *b);
bool IsEmpty(const tSet *set);
int Size(const tSet *set);
int Card(const tSet *set);
int Minimum(tSet *set);
int Maximum(tSet *set);
void WriteSet(FILE *file, tSet *set);

#endif
