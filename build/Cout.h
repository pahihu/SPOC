#ifndef SPOC_COUT_H
#define SPOC_COUT_H

#include "Tree.h"

typedef enum { xxTerminateOnError, xxContinueOnError, xxStoppOnError } eErrorModes;

extern eErrorModes ErrorMode;
extern void OutputC(char *, tTree);
extern void MarkCCodeUsage(tStringRef, tPosition, int);

extern void CodeSymRef(tTree, tSymbol, bool);
extern void CShowSym(tTree, tSymbol);
extern int CountSpec(tTree);
extern int CountRepDecls(tTree);
extern int CountAltRepDecls(tTree);
extern void CodeMainEntryParameters(tTree);
extern bool IsASEntry(tTree);
extern void GenStatics(tTree);
extern void GenShowValue(tTree, tTree, tSymbol);
extern void OccCodeType(tTree);
extern tTree GenTypeDef(tTree T);
extern tTree GenDeclStruct(tTree T);
extern tTree GenCode(tTree T);
extern tTree GenOccPrototypes(tTree);
extern tTree GenCPrototype(tTree);
extern int MapKinds(tTree, tTree, tSymbol);
extern tSymbol CalcParent(tTree T);
extern tIdent CalcModule(tTree);
extern tStringRef CalcHeader(tTree);
extern tUsage CalcUsage(tTree);
extern bool IsAtomicProc(tTree);
extern bool IsParProc(tTree);
extern bool IsSTVFunction(tTree);
extern bool IsAtomic(tTree);
extern bool IsLocal(tSymbol);
extern bool IsNonLocal(tSymbol);
extern bool IsPrototype(tTree);
extern void MarkRefParent(tSymbol, tTree, tVUsage);
extern tTree GenCGDebug(tTree);

#endif
