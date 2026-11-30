/* Parallel access analysis and usage sets. */

#include "ParUsage.h"
#include <stdio.h>
#include <stdlib.h>
#include "Tree.h"

typedef tSet *pSet;

static int UEMode = xxError;
#define IsLVExprList(EL) EL->ExprList.LV
#define IsSimpEl(S) S->Element.SE
#define IsParAssigned(E) E->ElementalExpr.PAR

/*#define EXCLUDE_REPORTED_CONFLICTS*/
/*{{{  static void AllowNoValAbbrev(tSymbol this, tSymbol scope, tPosition P, tTree E)*/
static void AllowNoValAbbrev(tSymbol this, tSymbol scope, tPosition P, tTree E)
{
    tTree EL = CreateElementList(E);

    while (scope != this)
        if (CheckForValAbbrev(this, SymbolKind(scope), EL)) {
            Message("Variable has been VAL abbreviated", UEMode, P);
            return;
        } else if (CheckForAbbrev(this, SymbolKind(scope), EL)) {
            Message("Variable has been abbreviated", UEMode, P);
            return;
        } else
            scope = Symbol(scope).Scope;
}

/*}}}*/
/*{{{  static void AllowNoAbbrev(tSymbol this, tSymbol scope, tPosition P, tTree E)*/
static void AllowNoAbbrev(tSymbol this, tSymbol scope, tPosition P, tTree E)
{
    tTree EL = CreateElementList(E);

    while (scope != this)
        if (CheckForAbbrev(this, SymbolKind(scope), EL)) {
            Message("Variable has been abbreviated", UEMode, P);
            return;
        } else
            scope = Symbol(scope).Scope;
}

/*}}}*/
/*{{{  void AllowNoAbbrevInProc(tSymbol proc,tSymbol scope, tParUsage U, tPosition P)*/
void AllowNoAbbrevInProc(tSymbol proc, tSymbol scope, tParUsage U, tPosition P)
{
    while (scope != proc) {
        if (CheckForValAbbrevInProc(SymbolKind(scope), U)) {
            Message("Procedure assigns to variables which have since been VAL abbreviated", UEMode,
                    P);
            return;
        } else if (CheckForAbbrevInProc(SymbolKind(scope), U)) {
            Message("Procedure uses variables which have since been abbreviated", UEMode, P);
            return;
        } else
            scope = Symbol(scope).Scope;
    }
}

/*}}}*/

/*{{{  static void RemoveLocalSymbols(pSet S, int Depth)*/
static void RemoveLocalSymbols(pSet S, int Depth)
{
    int i;
    for (i = Minimum(S); i <= Maximum(S); i++)
        if (IsElement(i, S))
            if (Symbol(i).Depth > Depth)
                Exclude(S, i);
}

/*}}}*/

/*{{{  static void ReportUsages(tParUsage ALL, tParUsage U, tPosition P)*/
static void ReportUsages(tParUsage ALL, tParUsage U, tPosition P)
{
    int i;
    tSet D;
    MakeSet(&D, SymSize + 1);
    Assign(&D, &ALL->W);
    Intersection(&D, &U->W);
    for (i = Minimum(&D); i <= Maximum(&D); i++)
        if (IsElement(i, &D)) {
            MessageI("\tWrite/Write Conflict on ", xxInformation, P, xxIdent,
                     (char *)&Symbol(i).Id);
#ifdef EXCLUDE_REPORTED_CONFLICTS
            Exclude(&ALL->W, i);
            Exclude(&U->W, i);
#else
            Exclude(&ALL->R, i);
            Exclude(&U->R, i);
#endif
        }
    Assign(&D, &ALL->R);
    Intersection(&D, &U->W);
    for (i = Minimum(&D); i <= Maximum(&D); i++)
        if (IsElement(i, &D)) {
            MessageI("\tWrite/Read Conflict on ", xxInformation, P, xxIdent, (char *)&Symbol(i).Id);
#ifdef EXCLUDE_REPORTED_CONFLICTS
            Exclude(&ALL->R, i);
            Exclude(&U->W, i);
#endif
        }
    Assign(&D, &ALL->W);
    Intersection(&D, &U->R);
    for (i = Minimum(&D); i <= Maximum(&D); i++)
        if (IsElement(i, &D)) {
            MessageI("\tRead/Write Conflict on ", xxInformation, P, xxIdent, (char *)&Symbol(i).Id);
#ifdef EXCLUDE_REPORTED_CONFLICTS
            Exclude(&ALL->W, i);
            Exclude(&U->R, i);
#endif
        }
    ReleaseSet(&D);
}

/*}}}*/
/*{{{  static void ReportRepUsages(tParUsage U, tPosition P)*/
static void ReportRepUsages(tParUsage U, tPosition P)
{
    int i;
    tSet D;
    MakeSet(&D, SymSize + 1);
    Assign(&D, &U->R);
    Intersection(&D, &U->W);
    for (i = Minimum(&D); i <= Maximum(&D); i++)
        if (IsElement(i, &D)) {
            MessageI("\tWrite/Read Conflict on ", xxInformation, P, xxIdent, (char *)&Symbol(i).Id);
#ifdef EXCLUDE_REPORTED_CONFLICTS
            Exclude(&U->R, i);
            Exclude(&U->W, i);
#endif
        }
    ReleaseSet(&D);
    for (i = Minimum(&U->W); i <= Maximum(&U->W); i++)
        if (IsElement(i, &U->W)) {
            MessageI("\tWrite/Write Conflict on ", xxInformation, P, xxIdent,
                     (char *)&Symbol(i).Id);
#ifdef EXCLUDE_REPORTED_CONFLICTS
            Exclude(&U->W, i);
#endif
        }
}

/*}}}*/

static _Noreturn void PassFailed(const char *routine)
{
    (void)fprintf(stderr, "Error: module ParUsage, routine %s failed\n", routine);
    exit(EXIT_FAILURE);
}

static bool SetWriteUsage(tParUsage yyP6, tSymbol yyP5, tTree yyP4);
static bool SetReadUsage(tParUsage yyP11, tSymbol yyP10, tTree yyP9);
static tTree GetElement(tTree yyP17);
static tSymbol GetElementSymbol(tTree yyP18);
static tPosition GetElementPosition(tTree yyP19);
static int GetElementScope(tTree yyP20);
static bool CheckUnconstrained(tTree yyP50);
static tTree InsertAccess(tTree yyP54, tSymbol yyP53, tTree yyP52, pSet yyP51, bool *yyP55);
static bool IsElementSubset(tTree yyP58, tTree yyP57);
static tTree InsertElement(tTree yyP60, tTree yyP59, bool *yyP61);
static tTree MergeAccess(tTree yyP65, tTree yyP64, pSet yyP63, int yyP62);
static tTree MergeAccess2(tTree yyP69, tTree yyP68, pSet yyP67, int yyP66);
static tTree CopyElementList(tTree yyP70);
static tTree MergeElementList(tTree yyP72, tTree yyP71);
static void UsageCheckAccess(tTree yyP76, pSet yyP75, tTree yyP74, pSet yyP73);
static bool CheckElement(tTree yyP78, tTree yyP77);
static bool CheckEachElement(tTree yyP80, tTree yyP79);
static bool CheckElementVsElement(tTree yyP82, tTree yyP81);
static void UsageCheckRepWRAccess(tTree yyP88, pSet yyP87, tTree yyP86, pSet yyP85, int yyP84,
                                  tSymbol yyP83);
static bool CheckRepWRElementList(tTree yyP91, tTree yyP90, tSymbol yyP89);
static void UsageCheckRepAccess(tTree yyP95, pSet yyP94, int yyP93, tSymbol yyP92);
static bool CheckRepElementList(tTree yyP97, tSymbol yyP96);
static bool CheckRepEachElement(tTree yyP100, tTree yyP99, tSymbol yyP98);
static bool CheckRepElementVsElement(tTree yyP103, tTree yyP102, tSymbol yyP101);
static bool CheckAccessForSymbol(tTree yyP115, tSymbol yyP114);
static bool CheckAccessForAlias(tTree yyP119, pSet yyP118, tTree yyP117, pSet yyP116);
static bool CheckAccessVsElementList(tTree yyP122, tSymbol yyP121, tTree yyP120);
static bool IsChanType(tTree yyP123);
static tTree ElementRevLink(tTree yyP124);

tParUsage CreateUsage(tPosition yyP1)
{
    tParUsage U = (tParUsage)malloc(sizeof(tParUsageStruct));
    {
        if (U == NULL)
            Message("Malloc failure during usage checking", xxFatal, yyP1);
        MakeSet(&U->W, SymSize + 1);
        MakeSet(&U->R, SymSize + 1);
        U->WAL = mNoAccess();
        U->RAL = mNoAccess();
        U->Pos = yyP1;
    }
    return U;
}

bool AddWriteUsage(tParUsage yyP3, tTree yyP2)
{
    if (yyP3 == NULL) {
        return true;
    }
    if (Tree_IsType(yyP2, kElement)) {
        return SetWriteUsage(yyP3, GetElementSymbol(yyP2), yyP2);
    }
    return true;
}

static bool SetWriteUsage(tParUsage yyP6, tSymbol yyP5, tTree yyP4)
{
    {
        if (!((yyP4->Element.U == xxInput)))
            goto try_rule_1;
        {
            if (!((IsElement(yyP5, &yyP6->W))))
                goto try_rule_1;
        }
    }
    return false;
try_rule_1:;

    {
        if (!((yyP4->Element.U == xxOutput)))
            goto try_rule_2;
        {
            if (!((IsElement(Symbol(yyP5).Out, &yyP6->W))))
                goto try_rule_2;
        }
    }
    return false;
try_rule_2:;

    {
        bool yyV1;
        {
            if (!((yyP4->Element.U == xxInput)))
                goto try_rule_3;
            {
                yyP6->WAL = InsertAccess(yyP6->WAL, yyP5, yyP4, &yyP6->W, &yyV1);
            }
        }
        {
            return yyV1;
        }
    }
try_rule_3:;

    {
        bool yyV1;
        {
            if (!((yyP4->Element.U == xxOutput)))
                goto try_rule_4;
            {
                yyP6->WAL = InsertAccess(yyP6->WAL, Symbol(yyP5).Out, yyP4, &yyP6->W, &yyV1);
            }
        }
        {
            return yyV1;
        }
    }
try_rule_4:;

    {
        if (!((!IsChanType(SymbolType(yyP5)))))
            goto try_rule_5;
        {
            if (!((IsElement(yyP5, &yyP6->W))))
                goto try_rule_5;
            {
                AllowNoValAbbrev(yyP5, GetElementScope(yyP4), GetElementPosition(yyP4), yyP4);
            }
        }
    }
    return false;
try_rule_5:;

    {
        bool yyV1;
        {
            if (!((!IsChanType(SymbolType(yyP5)))))
                goto try_rule_6;
            {
                yyP6->WAL = InsertAccess(yyP6->WAL, yyP5, yyP4, &yyP6->W, &yyV1);
                AllowNoValAbbrev(yyP5, GetElementScope(yyP4), GetElementPosition(yyP4), yyP4);
            }
        }
        {
            return yyV1;
        }
    }
try_rule_6:;

    return true;
}

bool AddReadUsage(tParUsage yyP8, tTree yyP7)
{
    if (yyP8 == NULL) {
        return true;
    }
    {
        if (!((yyP7->Elemental.FLOut != NoTree)))
            goto try_rule_2;
    }
    return true;
try_rule_2:;

    if (Tree_IsType(yyP7, kElement)) {
        return SetReadUsage(yyP8, GetElementSymbol(yyP7), yyP7);
    }
    return true;
}

static bool SetReadUsage(tParUsage yyP11, tSymbol yyP10, tTree yyP9)
{
    {
        if (!((yyP9->Element.U == xxInput)))
            goto try_rule_1;
        {
            if (!((IsElement(yyP10, &yyP11->R))))
                goto try_rule_1;
        }
    }
    return false;
try_rule_1:;

    {
        if (!((yyP9->Element.U == xxOutput)))
            goto try_rule_2;
        {
            if (!((IsElement(Symbol(yyP10).Out, &yyP11->R))))
                goto try_rule_2;
        }
    }
    return false;
try_rule_2:;

    {
        bool yyV1;
        {
            if (!((yyP9->Element.U == xxInput)))
                goto try_rule_3;
            {
                yyP11->RAL = InsertAccess(yyP11->RAL, yyP10, yyP9, &yyP11->R, &yyV1);
            }
        }
        {
            return yyV1;
        }
    }
try_rule_3:;

    {
        bool yyV1;
        {
            if (!((yyP9->Element.U == xxOutput)))
                goto try_rule_4;
            {
                yyP11->RAL = InsertAccess(yyP11->RAL, Symbol(yyP10).Out, yyP9, &yyP11->R, &yyV1);
            }
        }
        {
            return yyV1;
        }
    }
try_rule_4:;

    {
        if (!((!IsChanType(SymbolType(yyP10)))))
            goto try_rule_5;
        {
            if (!((IsElement(yyP10, &yyP11->R))))
                goto try_rule_5;
            {
                AllowNoAbbrev(yyP10, GetElementScope(yyP9), GetElementPosition(yyP9), yyP9);
            }
        }
    }
    return false;
try_rule_5:;

    {
        bool yyV1;
        {
            if (!((!IsChanType(SymbolType(yyP10)))))
                goto try_rule_6;
            {
                yyP11->RAL = InsertAccess(yyP11->RAL, yyP10, yyP9, &yyP11->R, &yyV1);
                AllowNoAbbrev(yyP10, GetElementScope(yyP9), GetElementPosition(yyP9), yyP9);
            }
        }
        {
            return yyV1;
        }
    }
try_rule_6:;

    return true;
}

void AddInstanceLValues(tTree yyP13, tTree yyP12)
{
    if (Tree_IsType(yyP13, kNoFormal)) {
        if (yyP12->Kind == kNoExpr) {
            {
                IsLVExprList(yyP12) = false;
            }
            return;
        }
    }
    if (yyP13->Kind == kAFormal) {
        if (yyP13->AFormal.By->Kind == kByRef) {
            if (yyP12->Kind == kAnExpr) {
                if (yyP12->AnExpr.Expr->Kind == kElementalExpr) {
                    {
                        IsLVExprList(yyP12) = true;
                        IsParAssigned(yyP12->AnExpr.Expr) = true;
                        AddInstanceLValues(yyP13->AFormal.Next, yyP12->AnExpr.Next);
                    }
                    return;
                }
            }
        }
        if (yyP13->AFormal.By->Kind == kByVal) {
            if (yyP12->Kind == kAnExpr) {
                {
                    IsLVExprList(yyP12) = false;
                    AddInstanceLValues(yyP13->AFormal.Next, yyP12->AnExpr.Next);
                }
                return;
            }
        }
    };
}

void AddLValues(tTree yyP16, bool yyP15, bool yyP14)
{
    if (yyP16->Kind == kNoExpr) {
        {
            IsLVExprList(yyP16) = yyP15;
        }
        return;
    }
    if (yyP16->Kind == kAnExpr) {
        if (yyP16->AnExpr.Expr->Kind == kElementalExpr) {
            {
                IsLVExprList(yyP16) = yyP15;
                IsParAssigned(yyP16->AnExpr.Expr) = yyP14;
                AddLValues(yyP16->AnExpr.Next, yyP15, yyP14);
            }
            return;
        }
        {
            IsLVExprList(yyP16) = yyP15;
            AddLValues(yyP16->AnExpr.Next, yyP15, yyP14);
        }
        return;
    };
}

static tTree GetElement(tTree yyP17)
{
    if (Tree_IsType(yyP17, kIdentifier)) {
        return yyP17;
    }
    if (yyP17->Kind == kSubscript) {
        return GetElement(yyP17->Subscript.Next);
    }
    if (yyP17->Kind == kRange) {
        return GetElement(yyP17->Range.Next);
    }
    PassFailed("GetElement");
}

static tSymbol GetElementSymbol(tTree yyP18)
{
    if (Tree_IsType(yyP18, kIdentifier)) {
        return yyP18->Identifier.Sym;
    }
    if (yyP18->Kind == kSubscript) {
        return GetElementSymbol(yyP18->Subscript.Next);
    }
    if (yyP18->Kind == kRange) {
        return GetElementSymbol(yyP18->Range.Next);
    }
    PassFailed("GetElementSymbol");
}

static tPosition GetElementPosition(tTree yyP19)
{
    if (Tree_IsType(yyP19, kIdentifier)) {
        return yyP19->Identifier.Pos;
    }
    if (yyP19->Kind == kSubscript) {
        return GetElementPosition(yyP19->Subscript.Next);
    }
    if (yyP19->Kind == kRange) {
        return GetElementPosition(yyP19->Range.Next);
    }
    PassFailed("GetElementPosition");
}

static int GetElementScope(tTree yyP20)
{
    if (Tree_IsType(yyP20, kIdentifier)) {
        return yyP20->Identifier.Scope;
    }
    if (yyP20->Kind == kSubscript) {
        return GetElementScope(yyP20->Subscript.Next);
    }
    if (yyP20->Kind == kRange) {
        return GetElementScope(yyP20->Range.Next);
    }
    PassFailed("GetElementScope");
}

tParUsage DeleteUsage(tParUsage yyP21)
{
    return NoParUsage;
}

tParUsage CombineUsage(tParUsage yyP24, tParUsage yyP23, int yyP22)
{
    {
        RemoveLocalSymbols(&yyP23->W, yyP22);
        RemoveLocalSymbols(&yyP23->R, yyP22);
        Union(&yyP24->W, &yyP23->W);
        Union(&yyP24->R, &yyP23->R);
        yyP24->WAL = MergeAccess(yyP24->WAL, yyP23->WAL, &yyP24->W, yyP22);
        yyP24->RAL = MergeAccess(yyP24->RAL, yyP23->RAL, &yyP24->R, yyP22);
    }
    return yyP24;
}

tParUsage CombineFuncUsage(tParUsage yyP26, tTree yyP25)
{
    if (Tree_IsType(yyP25, kDefFunc)) {
        return CombineUsage(yyP26, yyP25->DefFunc.Valof->Valof.ExprList->ExprList.PUOut,
                            yyP25->DefFunc.Valof->Valof.VS);
    }
    if (Tree_IsType(yyP25, kDefIsFunc)) {
        return CombineUsage(yyP26, yyP25->DefIsFunc.ExprList->ExprList.PUOut,
                            Symbol(yyP25->DefIsFunc.Sym).Depth);
    }
    return yyP26;
}

tParUsage CheckUsage(tParUsage yyP30, tParUsage yyP29, tPosition yyP28, int yyP27)
{
    {
        UsageCheckAccess(yyP30->RAL, &yyP30->R, yyP29->WAL, &yyP29->W);
        UsageCheckAccess(yyP30->WAL, &yyP30->W, yyP29->WAL, &yyP29->W);
        UsageCheckAccess(yyP30->WAL, &yyP30->W, yyP29->RAL, &yyP29->R);
        if (!((IsDisjoint(&yyP30->R, &yyP29->W))))
            goto try_rule_1;
        {
            if (!((IsDisjoint(&yyP30->W, &yyP29->W))))
                goto try_rule_1;
            {
                if (!((IsDisjoint(&yyP30->W, &yyP29->R))))
                    goto try_rule_1;
            }
        }
    }
    return CombineUsage(yyP30, yyP29, yyP27);
try_rule_1:;

    {
        Message("Usage violation within this construct", UEMode, yyP28);
        ReportUsages(yyP30, yyP29, yyP28);
    }
    return CombineUsage(yyP30, yyP29, yyP27);
}

tParUsage CheckRepUsage(tParUsage yyP35, tParUsage yyP34, tTree yyP33, tPosition yyP32, int yyP31)
{
    {
        if (!((IsConstInt(yyP33->Replicator.For) && ValConstInt(yyP33->Replicator.For) == 1)))
            goto try_rule_1;
    }
    return CombineUsage(yyP35, yyP34, yyP31);
try_rule_1:;

    {
        UsageCheckRepAccess(yyP34->WAL, &yyP34->W, yyP31, yyP33->Replicator.Sym);
        UsageCheckRepWRAccess(yyP34->WAL, &yyP34->W, yyP34->RAL, &yyP34->R, yyP31,
                              yyP33->Replicator.Sym);
        RemoveLocalSymbols(&yyP34->W, yyP31);
        if (!((IsEmpty(&yyP34->W))))
            goto try_rule_2;
    }
    return CombineUsage(yyP35, yyP34, yyP31);
try_rule_2:;

    {
        Message("Parallel use violation within replicated PAR", UEMode, yyP32);
        ReportRepUsages(yyP34, yyP32);
    }
    return CombineUsage(yyP35, yyP34, yyP31);
}

bool CheckSimpleExpr(tTree yyP36)
{
    {
        if (!((IsConstInt(yyP36))))
            goto try_rule_1;
    }
    return true;
try_rule_1:;

    if (yyP36->Kind == kElementalExpr) {
        if (Tree_IsType(yyP36->ElementalExpr.Elemental, kIdentifier)) {
            {
                if (!((Tree_IsType(SymbolKind(yyP36->ElementalExpr.Elemental->Identifier.Sym),
                                   kReplicator))))
                    goto try_rule_2;
                {
                    if (!(CheckSimpleExpr(SymbolKind(yyP36->ElementalExpr.Elemental->Identifier.Sym)
                                              ->Replicator.From)))
                        goto try_rule_2;
                    {
                        if (!(CheckSimpleExpr(
                                SymbolKind(yyP36->ElementalExpr.Elemental->Identifier.Sym)
                                    ->Replicator.For)))
                            goto try_rule_2;
                    }
                }
            }
            return true;
        try_rule_2:;

            {
                if (!((Tree_IsType(SymbolKind(yyP36->ElementalExpr.Elemental->Identifier.Sym),
                                   kVal))))
                    goto try_rule_3;
                {
                    if (!(CheckSimpleExpr(
                            SymbolKind(yyP36->ElementalExpr.Elemental->Identifier.Sym)->Val.Expr)))
                        goto try_rule_3;
                }
            }
            return true;
        try_rule_3:;
        }
    }
    if (yyP36->Kind == kBinary) {
        if (yyP36->Binary.Op->Kind == kMultiply) {
            {
                if (!((IsConstInt(yyP36->Binary.Lop))))
                    goto try_rule_4;
                {
                    if (!(CheckSimpleExpr(yyP36->Binary.Rop)))
                        goto try_rule_4;
                }
            }
            return true;
        try_rule_4:;

            {
                if (!((IsConstInt(yyP36->Binary.Rop))))
                    goto try_rule_5;
                {
                    if (!(CheckSimpleExpr(yyP36->Binary.Lop)))
                        goto try_rule_5;
                }
            }
            return true;
        try_rule_5:;
        }
        if (yyP36->Binary.Op->Kind == kAdd) {
            {
                if (!(CheckSimpleExpr(yyP36->Binary.Lop)))
                    goto try_rule_6;
                {
                    if (!(CheckSimpleExpr(yyP36->Binary.Rop)))
                        goto try_rule_6;
                }
            }
            return true;
        try_rule_6:;
        }
        if (yyP36->Binary.Op->Kind == kSubtract) {
            {
                if (!(CheckSimpleExpr(yyP36->Binary.Lop)))
                    goto try_rule_7;
                {
                    if (!(CheckSimpleExpr(yyP36->Binary.Rop)))
                        goto try_rule_7;
                }
            }
            return true;
        try_rule_7:;
        }
    }
    if (yyP36->Kind == kUnary) {
        if (yyP36->Unary.Op->Kind == kAdd) {
            {
                if (!(CheckSimpleExpr(yyP36->Unary.Expr)))
                    goto try_rule_8;
            }
            return true;
        try_rule_8:;
        }
        if (yyP36->Unary.Op->Kind == kSubtract) {
            {
                if (!(CheckSimpleExpr(yyP36->Unary.Expr)))
                    goto try_rule_9;
            }
            return true;
        try_rule_9:;
        }
    }
    return false;
}

void SimplifyLinExpr(pLinExpr yyP39, tTree yyP38, int yyP37)
{
    {
        if (!((IsConstInt(yyP38))))
            goto try_rule_1;
        {
            AddLinExprConst(yyP39, yyP37 * ValConstInt(yyP38));
        }
    }
    return;
try_rule_1:;

    if (yyP38->Kind == kElementalExpr) {
        if (Tree_IsType(yyP38->ElementalExpr.Elemental, kIdentifier)) {
            {
                if (!((Tree_IsType(SymbolKind(yyP38->ElementalExpr.Elemental->Identifier.Sym),
                                   kReplicator))))
                    goto try_rule_2;
                {
                    AddLinExprCoef(yyP39, yyP38->ElementalExpr.Elemental->Identifier.Sym, yyP37);
                }
            }
            return;
        try_rule_2:;

            {
                if (!((Tree_IsType(SymbolKind(yyP38->ElementalExpr.Elemental->Identifier.Sym),
                                   kVal))))
                    goto try_rule_3;
                {
                    SimplifyLinExpr(
                        yyP39, SymbolKind(yyP38->ElementalExpr.Elemental->Identifier.Sym)->Val.Expr,
                        yyP37);
                }
            }
            return;
        try_rule_3:;
        }
    }
    if (yyP38->Kind == kBinary) {
        if (yyP38->Binary.Op->Kind == kMultiply) {
            {
                if (!((IsConstInt(yyP38->Binary.Lop))))
                    goto try_rule_4;
                {
                    SimplifyLinExpr(yyP39, yyP38->Binary.Rop,
                                    yyP37 * ValConstInt(yyP38->Binary.Lop));
                }
            }
            return;
        try_rule_4:;

            {
                if (!((IsConstInt(yyP38->Binary.Rop))))
                    goto try_rule_5;
                {
                    SimplifyLinExpr(yyP39, yyP38->Binary.Lop,
                                    yyP37 * ValConstInt(yyP38->Binary.Rop));
                }
            }
            return;
        try_rule_5:;
        }
        if (yyP38->Binary.Op->Kind == kAdd) {
            {
                SimplifyLinExpr(yyP39, yyP38->Binary.Lop, yyP37);
                SimplifyLinExpr(yyP39, yyP38->Binary.Rop, yyP37);
            }
            return;
        }
        if (yyP38->Binary.Op->Kind == kSubtract) {
            {
                SimplifyLinExpr(yyP39, yyP38->Binary.Lop, yyP37);
                SimplifyLinExpr(yyP39, yyP38->Binary.Rop, -yyP37);
            }
            return;
        }
    }
    if (yyP38->Kind == kUnary) {
        if (yyP38->Unary.Op->Kind == kAdd) {
            {
                SimplifyLinExpr(yyP39, yyP38->Unary.Expr, yyP37);
            }
            return;
        }
        if (yyP38->Unary.Op->Kind == kSubtract) {
            {
                SimplifyLinExpr(yyP39, yyP38->Unary.Expr, -yyP37);
            }
            return;
        }
    };
}

void RangeCheckLinExpr(tTree yyP43, pLinExpr yyP42, pLinExpr yyP41, tTree yyP40)
{
    {

        if (!yyP42->Const) {
            if (TestLinExpr_Const(yyP42, kLess, 0))
                Message("Array slice start potentially out of range", xxWarning,
                        yyP43->Elemental.Pos);
            else if (yyP40->Array.SE && TestLinExpr_LinExpr(yyP42, kGreaterEqual, yyP40->Array.LE))
                Message("Array slice start potentially out of range", xxWarning,
                        yyP43->Elemental.Pos);
            else
                DoLwrBndChk(yyP43) = false;
        }
        if (!yyP42->Const || !yyP41->Const) {
            if (yyP40->Array.SE &&
                TestLinExprPlusLinExpr_LinExpr(yyP42, yyP41, kGreater, yyP40->Array.LE))
                Message("Array slice end potentially out of range", xxWarning,
                        yyP43->Elemental.Pos);
            else
                DoUprBndChk(yyP43) = false;
        }
    }
    return;

    ;
}

void SubscriptCheckLinExpr(tTree yyP46, pLinExpr yyP45, tTree yyP44)
{
    if (Tree_IsType(yyP44, kArray)) {
        {

            if (TestLinExpr_Const(yyP45, kLess, 0))
                Message("Array subscript potentially out of range", xxWarning,
                        yyP46->Elemental.Pos);
            else if (yyP44->Array.SE && TestLinExpr_LinExpr(yyP45, kGreaterEqual, yyP44->Array.LE))
                Message("Array subscript potentially out of range", xxWarning,
                        yyP46->Elemental.Pos);
            else
                DoBndChk(yyP46) = false;
        }
        return;
    }
    {
        DoBndChk(yyP46) = false;
    }
    return;

    ;
}

void TransferLinExpr(tTree yyP49, pLinExpr yyP48, bool yyP47)
{
    if (Tree_IsType(yyP49, kArray)) {
        {
            yyP49->Array.LE = yyP48;
            yyP49->Array.SE = yyP47;
        }
        return;
    }
    return;

    ;
}

static bool CheckUnconstrained(tTree yyP50)
{
    if (Tree_IsType(yyP50, kIdentifier)) {
        return true;
    }
    if (yyP50->Kind == kRange) {
        {
            if (!((!IsSimpEl(yyP50))))
                goto try_rule_2;
            {
                if (!(CheckUnconstrained(yyP50->Range.Next)))
                    goto try_rule_2;
            }
        }
        return true;
    try_rule_2:;
    }
    if (yyP50->Kind == kSubscript) {
        {
            if (!((!IsSimpEl(yyP50))))
                goto try_rule_3;
            {
                if (!(CheckUnconstrained(yyP50->Subscript.Next)))
                    goto try_rule_3;
            }
        }
        return true;
    try_rule_3:;
    }
    return false;
}

static tTree InsertAccess(tTree yyP54, tSymbol yyP53, tTree yyP52, pSet yyP51, bool *yyP55)
{
    if (yyP54->Kind == kNoAccess) {
        {
            if (!((CheckUnconstrained(yyP52))))
                goto try_rule_1;
            {
                Include(yyP51, yyP53);
            }
        }
        *yyP55 = true;
        return yyP54;
    try_rule_1:;

        {
            *yyP55 = true;
            {
                tTree yyV1;
                yyV1 = MakeTree(kAnAccess);
                yyV1->AnAccess.Next = yyP54;
                yyV1->AnAccess.Sym = yyP53;
                yyV1->AnAccess.ElementList = CreateElementList(yyP52);
                return yyV1;
            }
        }
    }
    if (yyP54->Kind == kAnAccess) {
        {
            bool yyV1;
            {
                if (!((yyP53 > yyP54->AnAccess.Sym)))
                    goto try_rule_3;
                {
                    yyP54->AnAccess.Next =
                        InsertAccess(yyP54->AnAccess.Next, yyP53, yyP52, yyP51, &yyV1);
                }
            }
            *yyP55 = yyV1;
            {
                return yyP54;
            }
        }
    try_rule_3:;

        {
            if (!((yyP53 < yyP54->AnAccess.Sym)))
                goto try_rule_4;
            {
                if (!(CheckUnconstrained(yyP52)))
                    goto try_rule_4;
                {
                    Include(yyP51, yyP53);
                }
            }
        }
        *yyP55 = true;
        return yyP54->AnAccess.Next;
    try_rule_4:;

        {
            {
                if (!((yyP53 < yyP54->AnAccess.Sym)))
                    goto try_rule_5;
            }
            *yyP55 = true;
            {
                tTree yyV1;
                yyV1 = MakeTree(kAnAccess);
                yyV1->AnAccess.Next = yyP54;
                yyV1->AnAccess.Sym = yyP53;
                yyV1->AnAccess.ElementList = CreateElementList(yyP52);
                return yyV1;
            }
        }
    try_rule_5:;

        {
            if (!((yyP53 == yyP54->AnAccess.Sym)))
                goto try_rule_6;
            {
                if (!(CheckUnconstrained(yyP52)))
                    goto try_rule_6;
                {
                    Include(yyP51, yyP53);
                }
            }
        }
        *yyP55 = false;
        return yyP54->AnAccess.Next;
    try_rule_6:;

        {
            bool yyV1;
            {
                if (!((yyP53 == yyP54->AnAccess.Sym)))
                    goto try_rule_7;
                {
                    yyP54->AnAccess.ElementList =
                        InsertElement(yyP54->AnAccess.ElementList, GetElement(yyP52), &yyV1);
                }
            }
            *yyP55 = yyV1;
            {
                return yyP54;
            }
        }
    try_rule_7:;
    }
    PassFailed("InsertAccess");
}

tTree CreateElementList(tTree yyP56)
{
    if (Tree_IsType(yyP56, kIdentifier)) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kNoElement);
                return yyV1;
            }
        }
    }
    {
        {
            tTree yyV1;
            yyV1 = MakeTree(kAnElement);
            {
                tTree yyW1;
                yyW1 = MakeTree(kNoElement);
                yyV1->AnElement.Next = yyW1;
            }
            yyV1->AnElement.Element = GetElement(yyP56);
            return yyV1;
        }
    }
}

static bool IsElementSubset(tTree yyP58, tTree yyP57)
{
    if (Tree_IsType(yyP58, kIdentifier)) {
        if (Tree_IsType(yyP57, kIdentifier)) {
            return true;
        }
        {
            Message("Internal parallel usage error", xxError, yyP58->Identifier.Pos);
        }
        return true;
    }
    if (Tree_IsType(yyP57, kIdentifier)) {
        {
            Message("Internal parallel usage error", xxError, yyP57->Identifier.Pos);
        }
        return true;
    }
    if (Tree_IsType(yyP58, kElementAccess)) {
        if (Tree_IsType(yyP57, kElementAccess)) {
            {
                if (!((!IsSimpEl(yyP57))))
                    goto try_rule_4;
            }
            return IsElementSubset(yyP58->ElementAccess.Next, yyP57->ElementAccess.Next);
        try_rule_4:;
        }
    }
    {
        if (!((!IsSimpEl(yyP58))))
            goto try_rule_5;
    }
    return false;
try_rule_5:;

    if (yyP58->Kind == kSubscript) {
        if (yyP57->Kind == kSubscript) {
            {
                if (!((SameLinExpr(yyP58->Subscript.LE, yyP57->Subscript.LE))))
                    goto try_rule_6;
            }
            return IsElementSubset(yyP58->Subscript.Next, yyP57->Subscript.Next);
        try_rule_6:;
        }
    }
    if (yyP58->Kind == kRange) {
        if (yyP57->Kind == kRange) {
            {
                if (!((SameLinExpr(yyP58->Range.FromLE, yyP57->Range.FromLE))))
                    goto try_rule_7;
                {
                    if (!((SameLinExpr(yyP58->Range.ForLE, yyP57->Range.ForLE))))
                        goto try_rule_7;
                }
            }
            return IsElementSubset(yyP58->Range.Next, yyP57->Range.Next);
        try_rule_7:;
        }
    }
    return false;
}

static tTree InsertElement(tTree yyP60, tTree yyP59, bool *yyP61)
{
    if (yyP60->Kind == kNoElement) {
        {
            *yyP61 = true;
            {
                tTree yyV1;
                yyV1 = MakeTree(kAnElement);
                yyV1->AnElement.Next = yyP60;
                yyV1->AnElement.Element = yyP59;
                return yyV1;
            }
        }
    }
    if (yyP60->Kind == kAnElement) {
        {
            if (!((IsElementSubset(yyP59, yyP60->AnElement.Element))))
                goto try_rule_2;
        }
        *yyP61 = false;
        return yyP60;
    try_rule_2:;

        {
            bool yyV1;
            {
                yyP60->AnElement.Next = InsertElement(yyP60->AnElement.Next, yyP59, &yyV1);
            }
            *yyP61 = yyV1;
            {
                return yyP60;
            }
        }
    }
    PassFailed("InsertElement");
}

static tTree MergeAccess(tTree yyP65, tTree yyP64, pSet yyP63, int yyP62)
{
    if (yyP65->Kind == kNoAccess) {
        if (yyP64->Kind == kNoAccess) {
            return yyP65;
        }
        if (yyP64->Kind == kAnAccess) {
            {
                {
                    if (!((Symbol(yyP64->AnAccess.Sym).Depth <= yyP62)))
                        goto try_rule_4;
                }
                {
                    tTree yyV1;
                    yyV1 = MakeTree(kAnAccess);
                    yyV1->AnAccess.Next = MergeAccess(yyP65, yyP64->AnAccess.Next, yyP63, yyP62);
                    yyV1->AnAccess.Sym = yyP64->AnAccess.Sym;
                    yyV1->AnAccess.ElementList = CopyElementList(yyP64->AnAccess.ElementList);
                    return yyV1;
                }
            }
        try_rule_4:;
        }
    }
    if (yyP65->Kind == kAnAccess) {
        if (yyP64->Kind == kNoAccess) {
            {
                if (!((IsElement(yyP65->AnAccess.Sym, yyP63))))
                    goto try_rule_2;
            }
            return MergeAccess(yyP65->AnAccess.Next, yyP64, yyP63, yyP62);
        try_rule_2:;

            {
                yyP65->AnAccess.Next = MergeAccess(yyP65->AnAccess.Next, yyP64, yyP63, yyP62);
            }
            return yyP65;
        }
    }
    if (yyP64->Kind == kAnAccess) {
        {
            if (!((Symbol(yyP64->AnAccess.Sym).Depth > yyP62)))
                goto try_rule_5;
        }
        return yyP65;
    try_rule_5:;
    }
    return MergeAccess2(yyP65, yyP64, yyP63, yyP62);
}

static tTree MergeAccess2(tTree yyP69, tTree yyP68, pSet yyP67, int yyP66)
{
    if (yyP69->Kind == kAnAccess) {
        {
            if (!((IsElement(yyP69->AnAccess.Sym, yyP67))))
                goto try_rule_1;
        }
        return MergeAccess(yyP69->AnAccess.Next, yyP68, yyP67, yyP66);
    try_rule_1:;

        if (yyP68->Kind == kAnAccess) {
            {
                if (!((yyP69->AnAccess.Sym < yyP68->AnAccess.Sym)))
                    goto try_rule_3;
                {
                    yyP69->AnAccess.Next = MergeAccess(yyP69->AnAccess.Next, yyP68, yyP67, yyP66);
                }
            }
            return yyP69;
        try_rule_3:;

            {
                {
                    if (!((yyP68->AnAccess.Sym < yyP69->AnAccess.Sym)))
                        goto try_rule_4;
                }
                {
                    tTree yyV1;
                    yyV1 = MakeTree(kAnAccess);
                    yyV1->AnAccess.Next = MergeAccess(yyP69, yyP68->AnAccess.Next, yyP67, yyP66);
                    yyV1->AnAccess.Sym = yyP68->AnAccess.Sym;
                    yyV1->AnAccess.ElementList = yyP68->AnAccess.ElementList;
                    return yyV1;
                }
            }
        try_rule_4:;

            {
                if (!((yyP68->AnAccess.Sym == yyP69->AnAccess.Sym)))
                    goto try_rule_5;
                {
                    yyP69->AnAccess.ElementList =
                        MergeElementList(yyP69->AnAccess.ElementList, yyP68->AnAccess.ElementList);
                }
            }
            return yyP69;
        try_rule_5:;
        }
    }
    if (yyP68->Kind == kAnAccess) {
        {
            if (!((IsElement(yyP68->AnAccess.Sym, yyP67))))
                goto try_rule_2;
        }
        return MergeAccess(yyP69, yyP68->AnAccess.Next, yyP67, yyP66);
    try_rule_2:;
    }
    PassFailed("MergeAccess2");
}

static tTree CopyElementList(tTree yyP70)
{
    if (yyP70->Kind == kNoElement) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kNoElement);
                return yyV1;
            }
        }
    }
    if (yyP70->Kind == kAnElement) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kAnElement);
                yyV1->AnElement.Next = CopyElementList(yyP70->AnElement.Next);
                yyV1->AnElement.Element = yyP70->AnElement.Element;
                return yyV1;
            }
        }
    }
    PassFailed("CopyElementList");
}

static tTree MergeElementList(tTree yyP72, tTree yyP71)
{
    if (yyP71->Kind == kNoElement) {
        return yyP72;
    }
    if (yyP71->Kind == kAnElement) {
        {
            {
                bool yyV1;
                return MergeElementList(InsertElement(yyP72, yyP71->AnElement.Element, &yyV1),
                                        yyP71->AnElement.Next);
            }
        }
    }
    PassFailed("MergeElementList");
}

static void UsageCheckAccess(tTree yyP76, pSet yyP75, tTree yyP74, pSet yyP73)
{
    if (yyP76->Kind == kNoAccess) {
        if (yyP74->Kind == kNoAccess) {
            return;
        }
        if (yyP74->Kind == kAnAccess) {
            {
                if (!((!IsElement(yyP74->AnAccess.Sym, yyP75))))
                    goto try_rule_4;
                {
                    UsageCheckAccess(yyP76, yyP75, yyP74->AnAccess.Next, yyP73);
                }
            }
            return;
        try_rule_4:;

            {
                Include(yyP73, yyP74->AnAccess.Sym);
                UsageCheckAccess(yyP76, yyP75, yyP74->AnAccess.Next, yyP73);
            }
            return;
        }
    }
    if (yyP76->Kind == kAnAccess) {
        if (yyP74->Kind == kNoAccess) {
            {
                if (!((!IsElement(yyP76->AnAccess.Sym, yyP73))))
                    goto try_rule_2;
                {
                    UsageCheckAccess(yyP76->AnAccess.Next, yyP75, yyP74, yyP73);
                }
            }
            return;
        try_rule_2:;

            {
                Include(yyP75, yyP76->AnAccess.Sym);
                UsageCheckAccess(yyP76->AnAccess.Next, yyP75, yyP74, yyP73);
            }
            return;
        }
        if (yyP74->Kind == kAnAccess) {
            {
                if (!((yyP76->AnAccess.Sym < yyP74->AnAccess.Sym)))
                    goto try_rule_6;
                {
                    if (!((!IsElement(yyP76->AnAccess.Sym, yyP73))))
                        goto try_rule_6;
                    {
                        UsageCheckAccess(yyP76->AnAccess.Next, yyP75, yyP74, yyP73);
                    }
                }
            }
            return;
        try_rule_6:;

            {
                if (!((yyP76->AnAccess.Sym < yyP74->AnAccess.Sym)))
                    goto try_rule_7;
                {
                    Include(yyP75, yyP76->AnAccess.Sym);
                    UsageCheckAccess(yyP76->AnAccess.Next, yyP75, yyP74, yyP73);
                }
            }
            return;
        try_rule_7:;

            {
                if (!((yyP76->AnAccess.Sym > yyP74->AnAccess.Sym)))
                    goto try_rule_8;
                {
                    if (!((!IsElement(yyP74->AnAccess.Sym, yyP75))))
                        goto try_rule_8;
                    {
                        UsageCheckAccess(yyP76, yyP75, yyP74->AnAccess.Next, yyP73);
                    }
                }
            }
            return;
        try_rule_8:;

            {
                if (!((yyP76->AnAccess.Sym > yyP74->AnAccess.Sym)))
                    goto try_rule_9;
                {
                    Include(yyP73, yyP74->AnAccess.Sym);
                    UsageCheckAccess(yyP76, yyP75, yyP74->AnAccess.Next, yyP73);
                }
            }
            return;
        try_rule_9:;

            {
                if (!((yyP76->AnAccess.Sym == yyP74->AnAccess.Sym)))
                    goto try_rule_10;
                {
                    if (!((IsElement(yyP76->AnAccess.Sym, yyP73) ||
                           IsElement(yyP74->AnAccess.Sym, yyP75))))
                        goto try_rule_10;
                    {
                        Include(yyP75, yyP76->AnAccess.Sym);
                        Include(yyP73, yyP74->AnAccess.Sym);
                        UsageCheckAccess(yyP76->AnAccess.Next, yyP75, yyP74->AnAccess.Next, yyP73);
                    }
                }
            }
            return;
        try_rule_10:;

            {
                if (!((yyP76->AnAccess.Sym == yyP74->AnAccess.Sym)))
                    goto try_rule_11;
                {
                    if (!(CheckElement(yyP76->AnAccess.ElementList, yyP74->AnAccess.ElementList)))
                        goto try_rule_11;
                    {
                        UsageCheckAccess(yyP76->AnAccess.Next, yyP75, yyP74->AnAccess.Next, yyP73);
                    }
                }
            }
            return;
        try_rule_11:;

            {
                if (!((yyP76->AnAccess.Sym == yyP74->AnAccess.Sym)))
                    goto try_rule_12;
                {
                    Include(yyP75, yyP76->AnAccess.Sym);
                    Include(yyP73, yyP74->AnAccess.Sym);
                    UsageCheckAccess(yyP76->AnAccess.Next, yyP75, yyP74->AnAccess.Next, yyP73);
                }
            }
            return;
        try_rule_12:;
        }
    };
}

static bool CheckElement(tTree yyP78, tTree yyP77)
{
    if (yyP78->Kind == kNoElement) {
        return true;
    }
    if (yyP78->Kind == kAnElement) {
        {
            if (!(CheckEachElement(yyP78->AnElement.Element, yyP77)))
                goto try_rule_2;
            {
                if (!(CheckElement(yyP78->AnElement.Next, yyP77)))
                    goto try_rule_2;
            }
        }
        return true;
    try_rule_2:;
    }
    return false;
}

static bool CheckEachElement(tTree yyP80, tTree yyP79)
{
    if (yyP79->Kind == kNoElement) {
        return true;
    }
    if (yyP79->Kind == kAnElement) {
        {
            if (!(CheckElementVsElement(yyP80, yyP79->AnElement.Element)))
                goto try_rule_2;
            {
                if (!(CheckEachElement(yyP80, yyP79->AnElement.Next)))
                    goto try_rule_2;
            }
        }
        return true;
    try_rule_2:;
    }
    return false;
}

static bool CheckElementVsElement(tTree yyP82, tTree yyP81)
{
    if (yyP82 == NULL) {
        return false;
    }
    if (yyP81 == NULL) {
        return false;
    }
    if (Tree_IsType(yyP82, kIdentifier)) {
        if (Tree_IsType(yyP81, kIdentifier)) {
            return CheckElementVsElement(ElementRevLink(yyP82), ElementRevLink(yyP81));
        }
        {
            Message("Internal parallel usage error", xxError, yyP82->Identifier.Pos);
        }
        return false;
    }
    if (Tree_IsType(yyP81, kIdentifier)) {
        {
            Message("Internal parallel usage error", xxError, yyP81->Identifier.Pos);
        }
        return false;
    }
    if (Tree_IsType(yyP82, kElementAccess)) {
        if (Tree_IsType(yyP81, kElementAccess)) {
            {
                if (!((!IsSimpEl(yyP82))))
                    goto try_rule_6;
            }
            return CheckElementVsElement(ElementRevLink(yyP82), ElementRevLink(yyP81));
        try_rule_6:;

            {
                if (!((!IsSimpEl(yyP81))))
                    goto try_rule_7;
            }
            return CheckElementVsElement(ElementRevLink(yyP82), ElementRevLink(yyP81));
        try_rule_7:;
        }
    }
    if (yyP82->Kind == kSubscript) {
        if (yyP81->Kind == kSubscript) {
            {
                if (!((!TestLinExpr_LinExpr(yyP82->Subscript.LE, kEqual, yyP81->Subscript.LE))))
                    goto try_rule_8;
            }
            return true;
        try_rule_8:;
        }
        if (yyP81->Kind == kRange) {
            {
                if (!((!TestLinExprInRange(yyP82->Subscript.LE, yyP81->Range.FromLE,
                                           yyP81->Range.ForLE))))
                    goto try_rule_10;
            }
            return true;
        try_rule_10:;
        }
    }
    if (yyP82->Kind == kRange) {
        if (yyP81->Kind == kSubscript) {
            {
                if (!((!TestLinExprInRange(yyP81->Subscript.LE, yyP82->Range.FromLE,
                                           yyP82->Range.ForLE))))
                    goto try_rule_9;
            }
            return true;
        try_rule_9:;
        }
        if (yyP81->Kind == kRange) {
            {
                if (!((TestLinExprPlusLinExpr_LinExpr(yyP82->Range.FromLE, yyP82->Range.ForLE,
                                                      kLessEqual, yyP81->Range.FromLE))))
                    goto try_rule_11;
            }
            return true;
        try_rule_11:;

            {
                if (!((TestLinExprPlusLinExpr_LinExpr(yyP81->Range.FromLE, yyP81->Range.ForLE,
                                                      kLessEqual, yyP82->Range.FromLE))))
                    goto try_rule_12;
            }
            return true;
        try_rule_12:;
        }
    }
    if (Tree_IsType(yyP82, kElementAccess)) {
        if (Tree_IsType(yyP81, kElementAccess)) {
            return CheckElementVsElement(ElementRevLink(yyP82), ElementRevLink(yyP81));
        }
    }
    PassFailed("CheckElementVsElement");
}

static void UsageCheckRepWRAccess(tTree yyP88, pSet yyP87, tTree yyP86, pSet yyP85, int yyP84,
                                  tSymbol yyP83)
{
    if (yyP88->Kind == kNoAccess) {
        return;
    }
    if (yyP88->Kind == kAnAccess) {
        {
            if (!((Symbol(yyP88->AnAccess.Sym).Depth > yyP84)))
                goto try_rule_2;
        }
        return;
    try_rule_2:;

        if (yyP86->Kind == kNoAccess) {
            {
                if (!((!IsElement(yyP88->AnAccess.Sym, yyP85))))
                    goto try_rule_3;
                {
                    UsageCheckRepWRAccess(yyP88->AnAccess.Next, yyP87, yyP86, yyP85, yyP84, yyP83);
                }
            }
            return;
        try_rule_3:;

            {
                Include(yyP87, yyP88->AnAccess.Sym);
                UsageCheckRepWRAccess(yyP88->AnAccess.Next, yyP87, yyP86, yyP85, yyP84, yyP83);
            }
            return;
        }
        if (yyP86->Kind == kAnAccess) {
            {
                if (!((yyP88->AnAccess.Sym < yyP86->AnAccess.Sym)))
                    goto try_rule_5;
                {
                    if (!((!IsElement(yyP88->AnAccess.Sym, yyP85))))
                        goto try_rule_5;
                    {
                        UsageCheckRepWRAccess(yyP88->AnAccess.Next, yyP87, yyP86, yyP85, yyP84,
                                              yyP83);
                    }
                }
            }
            return;
        try_rule_5:;

            {
                if (!((yyP88->AnAccess.Sym < yyP86->AnAccess.Sym)))
                    goto try_rule_6;
                {
                    Include(yyP87, yyP88->AnAccess.Sym);
                    UsageCheckRepWRAccess(yyP88->AnAccess.Next, yyP87, yyP86, yyP85, yyP84, yyP83);
                }
            }
            return;
        try_rule_6:;

            {
                if (!((yyP88->AnAccess.Sym > yyP86->AnAccess.Sym)))
                    goto try_rule_7;
                {
                    if (!((!IsElement(yyP88->AnAccess.Sym, yyP85))))
                        goto try_rule_7;
                    {
                        UsageCheckRepWRAccess(yyP88, yyP87, yyP86->AnAccess.Next, yyP85, yyP84,
                                              yyP83);
                    }
                }
            }
            return;
        try_rule_7:;

            {
                if (!((yyP88->AnAccess.Sym > yyP86->AnAccess.Sym)))
                    goto try_rule_8;
                {
                    Include(yyP87, yyP88->AnAccess.Sym);
                    UsageCheckRepWRAccess(yyP88, yyP87, yyP86->AnAccess.Next, yyP85, yyP84, yyP83);
                }
            }
            return;
        try_rule_8:;

            {
                if (!((yyP88->AnAccess.Sym == yyP86->AnAccess.Sym)))
                    goto try_rule_9;
                {
                    if (!(CheckRepWRElementList(yyP88->AnAccess.ElementList,
                                                yyP86->AnAccess.ElementList, yyP83)))
                        goto try_rule_9;
                    {
                        UsageCheckRepWRAccess(yyP88->AnAccess.Next, yyP87, yyP86->AnAccess.Next,
                                              yyP85, yyP84, yyP83);
                    }
                }
            }
            return;
        try_rule_9:;

            {
                if (!((yyP88->AnAccess.Sym == yyP86->AnAccess.Sym)))
                    goto try_rule_10;
                {
                    Include(yyP87, yyP88->AnAccess.Sym);
                    Include(yyP85, yyP86->AnAccess.Sym);
                    UsageCheckRepWRAccess(yyP88->AnAccess.Next, yyP87, yyP86->AnAccess.Next, yyP85,
                                          yyP84, yyP83);
                }
            }
            return;
        try_rule_10:;
        }
    };
}

static bool CheckRepWRElementList(tTree yyP91, tTree yyP90, tSymbol yyP89)
{
    if (yyP91->Kind == kAnElement) {
        {
            if (!(CheckRepWRElementList(yyP91->AnElement.Next, yyP90, yyP89)))
                goto try_rule_1;
            {
                if (!(CheckRepEachElement(yyP91->AnElement.Element, yyP90, yyP89)))
                    goto try_rule_1;
            }
        }
        return true;
    try_rule_1:;
    }
    if (yyP91->Kind == kNoElement) {
        return true;
    }
    return false;
}

static void UsageCheckRepAccess(tTree yyP95, pSet yyP94, int yyP93, tSymbol yyP92)
{
    if (yyP95->Kind == kNoAccess) {
        return;
    }
    if (yyP95->Kind == kAnAccess) {
        {
            if (!((Symbol(yyP95->AnAccess.Sym).Depth <= yyP93)))
                goto try_rule_2;
            {
                if (!(CheckRepElementList(yyP95->AnAccess.ElementList, yyP92)))
                    goto try_rule_2;
                {
                    UsageCheckRepAccess(yyP95->AnAccess.Next, yyP94, yyP93, yyP92);
                }
            }
        }
        return;
    try_rule_2:;

        {
            if (!((Symbol(yyP95->AnAccess.Sym).Depth <= yyP93)))
                goto try_rule_3;
            {
                Include(yyP94, yyP95->AnAccess.Sym);
                UsageCheckRepAccess(yyP95->AnAccess.Next, yyP94, yyP93, yyP92);
            }
        }
        return;
    try_rule_3:;

        return;
    };
}

static bool CheckRepElementList(tTree yyP97, tSymbol yyP96)
{
    if (yyP97->Kind == kAnElement) {
        {
            if (!(CheckRepElementList(yyP97->AnElement.Next, yyP96)))
                goto try_rule_1;
            {
                if (!(CheckRepEachElement(yyP97->AnElement.Element, yyP97, yyP96)))
                    goto try_rule_1;
            }
        }
        return true;
    try_rule_1:;
    }
    if (yyP97->Kind == kNoElement) {
        return true;
    }
    return false;
}

static bool CheckRepEachElement(tTree yyP100, tTree yyP99, tSymbol yyP98)
{
    if (yyP99->Kind == kNoElement) {
        return true;
    }
    if (yyP99->Kind == kAnElement) {
        {
            if (!(CheckRepElementVsElement(yyP100, yyP99->AnElement.Element, yyP98)))
                goto try_rule_2;
            {
                if (!(CheckRepEachElement(yyP100, yyP99->AnElement.Next, yyP98)))
                    goto try_rule_2;
            }
        }
        return true;
    try_rule_2:;
    }
    return false;
}

static bool CheckRepElementVsElement(tTree yyP103, tTree yyP102, tSymbol yyP101)
{
    if (yyP103 == NULL) {
        return false;
    }
    if (yyP102 == NULL) {
        return false;
    }
    if (Tree_IsType(yyP103, kIdentifier)) {
        if (Tree_IsType(yyP102, kIdentifier)) {
            return CheckRepElementVsElement(ElementRevLink(yyP103), ElementRevLink(yyP102), yyP101);
        }
        {
            Message("Internal parallel usage error", xxError, yyP103->Identifier.Pos);
        }
        return false;
    }
    if (Tree_IsType(yyP102, kIdentifier)) {
        {
            Message("Internal parallel usage error", xxError, yyP102->Identifier.Pos);
        }
        return false;
    }
    if (Tree_IsType(yyP103, kElementAccess)) {
        if (Tree_IsType(yyP102, kElementAccess)) {
            {
                if (!((!IsSimpEl(yyP103))))
                    goto try_rule_6;
            }
            return CheckRepElementVsElement(ElementRevLink(yyP103), ElementRevLink(yyP102), yyP101);
        try_rule_6:;

            {
                if (!((!IsSimpEl(yyP102))))
                    goto try_rule_7;
            }
            return CheckRepElementVsElement(ElementRevLink(yyP103), ElementRevLink(yyP102), yyP101);
        try_rule_7:;
        }
    }
    if (yyP103->Kind == kSubscript) {
        if (yyP102->Kind == kSubscript) {
            {
                if (!((TestLinExprsDistinctWrtRep(yyP103->Subscript.LE, yyP102->Subscript.LE,
                                                  yyP101))))
                    goto try_rule_8;
            }
            return true;
        try_rule_8:;
        }
        if (yyP102->Kind == kRange) {
            {
                if (!((TestLinExprsDistinctWrtRepOverRange(yyP103->Subscript.LE,
                                                           yyP102->Range.FromLE, yyP101, NULL,
                                                           yyP102->Range.ForLE))))
                    goto try_rule_10;
            }
            return true;
        try_rule_10:;
        }
    }
    if (yyP103->Kind == kRange) {
        if (yyP102->Kind == kSubscript) {
            {
                if (!((TestLinExprsDistinctWrtRepOverRange(yyP102->Subscript.LE,
                                                           yyP103->Range.FromLE, yyP101, NULL,
                                                           yyP103->Range.ForLE))))
                    goto try_rule_9;
            }
            return true;
        try_rule_9:;
        }
        if (yyP102->Kind == kRange) {
            {
                if (!((TestLinExprsDistinctWrtRepOverRange(
                        yyP103->Range.FromLE, yyP102->Range.FromLE, yyP101, yyP103->Range.ForLE,
                        yyP102->Range.ForLE))))
                    goto try_rule_11;
            }
            return true;
        try_rule_11:;
        }
    }
    if (Tree_IsType(yyP103, kElementAccess)) {
        if (Tree_IsType(yyP102, kElementAccess)) {
            return CheckRepElementVsElement(ElementRevLink(yyP103), ElementRevLink(yyP102), yyP101);
        }
    }
    PassFailed("CheckRepElementVsElement");
}

bool CheckForValAbbrev(tSymbol yyP106, tTree yyP105, tTree yyP104)
{
    if (yyP105 == NULL) {
        return false;
    }
    if (Tree_IsType(yyP105, kAVal)) {
        {
            if (!((IsElement(yyP106, &yyP105->AVal.Expr->Expr.PUOut->R))))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;

        if (yyP104->Kind == kNoElement) {
            return CheckAccessForSymbol(yyP105->AVal.Expr->Expr.PUOut->RAL, yyP106);
        }
        {
            if (!((!CheckAccessVsElementList(yyP105->AVal.Expr->Expr.PUOut->RAL, yyP106, yyP104))))
                goto try_rule_4;
        }
        return true;
    try_rule_4:;
    }
    return false;
}

bool CheckForAbbrev(tSymbol yyP109, tTree yyP108, tTree yyP107)
{
    if (yyP108 == NULL) {
        return false;
    }
    if (yyP108->Kind == kIs) {
        {
            if (!((IsElement(yyP109, &yyP108->Is.Elemental->Element.PUOut->W))))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;

        if (yyP107->Kind == kNoElement) {
            return CheckAccessForSymbol(yyP108->Is.Elemental->Element.PUOut->WAL, yyP109);
        }
        {
            if (!((!CheckAccessVsElementList(yyP108->Is.Elemental->Element.PUOut->WAL, yyP109,
                                             yyP107))))
                goto try_rule_6;
        }
        return true;
    try_rule_6:;
    }
    if (Tree_IsType(yyP108, kRetypes)) {
        {
            if (!((IsElement(yyP109, &yyP108->Retypes.Elemental->Element.PUOut->W))))
                goto try_rule_3;
        }
        return true;
    try_rule_3:;

        if (yyP107->Kind == kNoElement) {
            return CheckAccessForSymbol(yyP108->Retypes.Elemental->Element.PUOut->WAL, yyP109);
        }
        {
            if (!((!CheckAccessVsElementList(yyP108->Retypes.Elemental->Element.PUOut->WAL, yyP109,
                                             yyP107))))
                goto try_rule_7;
        }
        return true;
    try_rule_7:;
    }
    return false;
}

bool CheckForValAbbrevInProc(tTree yyP111, tParUsage yyP110)
{
    if (yyP111 == NULL) {
        {
            return false;
        }
    }
    if (yyP110 == NULL) {
        {
            return false;
        }
    }
    if (Tree_IsType(yyP111, kAVal)) {
        {
            if (!((!IsDisjoint(&yyP111->AVal.Expr->Expr.PUOut->R, &yyP110->W))))
                goto try_rule_3;
        }
        return true;
    try_rule_3:;

        {
            if (!((CheckAccessForAlias(yyP111->AVal.Expr->Expr.PUOut->RAL,
                                       &yyP111->AVal.Expr->Expr.PUOut->R, yyP110->WAL,
                                       &yyP110->W))))
                goto try_rule_4;
        }
        return true;
    try_rule_4:;
    }
    return false;
}

bool CheckForAbbrevInProc(tTree yyP113, tParUsage yyP112)
{
    if (yyP112 == NULL) {
        {
            return false;
        }
    }
    if (yyP113 == NULL) {
        {
            return false;
        }
    }
    if (yyP113->Kind == kIs) {
        {
            if (!((!IsDisjoint(&yyP113->Is.Elemental->Element.PUOut->W, &yyP112->W))))
                goto try_rule_3;
        }
        return true;
    try_rule_3:;

        {
            if (!((!IsDisjoint(&yyP113->Is.Elemental->Element.PUOut->W, &yyP112->R))))
                goto try_rule_5;
        }
        return true;
    try_rule_5:;

        {
            if (!((CheckAccessForAlias(yyP113->Is.Elemental->Element.PUOut->WAL,
                                       &yyP113->Is.Elemental->Element.PUOut->W, yyP112->WAL,
                                       &yyP112->W))))
                goto try_rule_7;
        }
        return true;
    try_rule_7:;

        {
            if (!((CheckAccessForAlias(yyP113->Is.Elemental->Element.PUOut->WAL,
                                       &yyP113->Is.Elemental->Element.PUOut->W, yyP112->RAL,
                                       &yyP112->R))))
                goto try_rule_9;
        }
        return true;
    try_rule_9:;
    }
    if (Tree_IsType(yyP113, kRetypes)) {
        {
            if (!((!IsDisjoint(&yyP113->Retypes.Elemental->Element.PUOut->W, &yyP112->W))))
                goto try_rule_4;
        }
        return true;
    try_rule_4:;

        {
            if (!((!IsDisjoint(&yyP113->Retypes.Elemental->Element.PUOut->W, &yyP112->R))))
                goto try_rule_6;
        }
        return true;
    try_rule_6:;

        {
            if (!((CheckAccessForAlias(yyP113->Retypes.Elemental->Element.PUOut->WAL,
                                       &yyP113->Retypes.Elemental->Element.PUOut->W, yyP112->WAL,
                                       &yyP112->W))))
                goto try_rule_8;
        }
        return true;
    try_rule_8:;

        {
            if (!((CheckAccessForAlias(yyP113->Retypes.Elemental->Element.PUOut->WAL,
                                       &yyP113->Retypes.Elemental->Element.PUOut->W, yyP112->RAL,
                                       &yyP112->R))))
                goto try_rule_10;
        }
        return true;
    try_rule_10:;
    }
    return false;
}

static bool CheckAccessForSymbol(tTree yyP115, tSymbol yyP114)
{
    if (yyP115->Kind == kAnAccess) {
        {
            if (!((yyP115->AnAccess.Sym < yyP114)))
                goto try_rule_1;
            {
                if (!(CheckAccessForSymbol(yyP115->AnAccess.Next, yyP114)))
                    goto try_rule_1;
            }
        }
        return true;
    try_rule_1:;

        {
            if (!((yyP115->AnAccess.Sym == yyP114)))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;
    }
    return false;
}

static bool CheckAccessForAlias(tTree yyP119, pSet yyP118, tTree yyP117, pSet yyP116)
{
    if (yyP119->Kind == kAnAccess) {
        if (yyP117->Kind == kNoAccess) {
            {
                if (!((IsElement(yyP119->AnAccess.Sym, yyP116))))
                    goto try_rule_1;
            }
            return true;
        try_rule_1:;

            {
                if (!(CheckAccessForAlias(yyP119->AnAccess.Next, yyP118, yyP117, yyP116)))
                    goto try_rule_2;
            }
            return true;
        try_rule_2:;
        }
        if (yyP117->Kind == kAnAccess) {
            {
                if (!((yyP119->AnAccess.Sym < yyP117->AnAccess.Sym)))
                    goto try_rule_5;
                {
                    if (!((IsElement(yyP119->AnAccess.Sym, yyP116))))
                        goto try_rule_5;
                }
            }
            return true;
        try_rule_5:;

            {
                if (!((yyP119->AnAccess.Sym < yyP117->AnAccess.Sym)))
                    goto try_rule_6;
                {
                    if (!(CheckAccessForAlias(yyP119->AnAccess.Next, yyP118, yyP117, yyP116)))
                        goto try_rule_6;
                }
            }
            return true;
        try_rule_6:;

            {
                if (!((yyP119->AnAccess.Sym > yyP117->AnAccess.Sym)))
                    goto try_rule_7;
                {
                    if (!((IsElement(yyP117->AnAccess.Sym, yyP118))))
                        goto try_rule_7;
                }
            }
            return true;
        try_rule_7:;

            {
                if (!((yyP119->AnAccess.Sym > yyP117->AnAccess.Sym)))
                    goto try_rule_8;
                {
                    if (!(CheckAccessForAlias(yyP119, yyP118, yyP117->AnAccess.Next, yyP116)))
                        goto try_rule_8;
                }
            }
            return true;
        try_rule_8:;

            {
                if (!((yyP119->AnAccess.Sym == yyP117->AnAccess.Sym)))
                    goto try_rule_9;
                {
                    if (!((!CheckElement(yyP119->AnAccess.ElementList,
                                         yyP117->AnAccess.ElementList))))
                        goto try_rule_9;
                    {
                        if (!(CheckAccessForAlias(yyP119->AnAccess.Next, yyP118,
                                                  yyP117->AnAccess.Next, yyP116)))
                            goto try_rule_9;
                    }
                }
            }
            return true;
        try_rule_9:;

            {
                if (!((yyP119->AnAccess.Sym == yyP117->AnAccess.Sym)))
                    goto try_rule_10;
                {
                    if (!(CheckAccessForAlias(yyP119->AnAccess.Next, yyP118, yyP117->AnAccess.Next,
                                              yyP116)))
                        goto try_rule_10;
                }
            }
            return true;
        try_rule_10:;
        }
    }
    if (yyP119->Kind == kNoAccess) {
        if (yyP117->Kind == kAnAccess) {
            {
                if (!((IsElement(yyP117->AnAccess.Sym, yyP118))))
                    goto try_rule_3;
            }
            return true;
        try_rule_3:;

            {
                if (!(CheckAccessForAlias(yyP119, yyP118, yyP117->AnAccess.Next, yyP116)))
                    goto try_rule_4;
            }
            return true;
        try_rule_4:;
        }
    }
    return false;
}

static bool CheckAccessVsElementList(tTree yyP122, tSymbol yyP121, tTree yyP120)
{
    if (yyP122->Kind == kNoAccess) {
        return true;
    }
    if (yyP122->Kind == kAnAccess) {
        {
            if (!((yyP122->AnAccess.Sym > yyP121)))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;

        {
            if (!((yyP122->AnAccess.Sym < yyP121)))
                goto try_rule_3;
            {
                if (!(CheckAccessVsElementList(yyP122->AnAccess.Next, yyP121, yyP120)))
                    goto try_rule_3;
            }
        }
        return true;
    try_rule_3:;

        {
            if (!((yyP122->AnAccess.Sym == yyP121)))
                goto try_rule_4;
            {
                if (!(CheckElement(yyP120, yyP122->AnAccess.ElementList)))
                    goto try_rule_4;
            }
        }
        return true;
    try_rule_4:;
    }
    return false;
}

static bool IsChanType(tTree yyP123)
{
    if (Tree_IsType(yyP123, kArray)) {
        {
            if (!(IsChanType(yyP123->Array.Type)))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;
    }
    if (yyP123->Kind == kChan) {
        return true;
    }
    return false;
}

static tTree ElementRevLink(tTree yyP124)
{
    return yyP124->Element.RVL;
}

void BeginParUsage(void)
{

    if (IS_Mode(xxUsageWarnings))
        UEMode = xxWarning;
}
