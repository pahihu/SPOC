#ifndef SPOC_PARUSAGE_H
#define SPOC_PARUSAGE_H

#include "Tree.h"

#include "CompilerSets.h"

struct tParUsageStruct {
    tPosition Pos;
    tSet W;
    tSet R;
    tTree WAL; /* written symbol access list */
    tTree RAL; /* read symbol access list */
};

#define NoParUsage ((tParUsage)NULL)
extern void AllowNoAbbrevInProc(tSymbol proc, tSymbol scope, tParUsage U, tPosition P);

extern tParUsage CreateUsage(tPosition);
extern bool AddWriteUsage(tParUsage, tTree);
extern bool AddReadUsage(tParUsage, tTree);
extern void AddInstanceLValues(tTree, tTree);
extern void AddLValues(tTree, bool, bool);
extern tParUsage DeleteUsage(tParUsage);
extern tParUsage CombineUsage(tParUsage, tParUsage, int);
extern tParUsage CombineFuncUsage(tParUsage, tTree);
extern tParUsage CheckUsage(tParUsage, tParUsage, tPosition, int);
extern tParUsage CheckRepUsage(tParUsage, tParUsage, tTree, tPosition, int);
extern bool CheckSimpleExpr(tTree);
extern void SimplifyLinExpr(pLinExpr, tTree, int);
extern void RangeCheckLinExpr(tTree, pLinExpr, pLinExpr, tTree);
extern void SubscriptCheckLinExpr(tTree, pLinExpr, tTree);
extern void TransferLinExpr(tTree, pLinExpr, bool);
extern bool CheckForAbbrev(tSymbol, tTree, tTree);
extern bool CheckForValAbbrev(tSymbol, tTree, tTree);
extern bool CheckForAbbrevInProc(tTree, tParUsage);
extern bool CheckForValAbbrevInProc(tTree, tParUsage);
extern tTree CreateElementList(tTree);

extern void BeginParUsage(void);

#endif
