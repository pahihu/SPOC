#include "TreeFix.h"

#include <stdio.h>
#include <stdlib.h>

static _Noreturn void PassFailed(const char *routine)
{
    fprintf(stderr, "Error: module TreeFix, routine %s failed\n", routine);
    exit(EXIT_FAILURE);
}

tTree mArrayFromExprList(tTree dimensions, tTree element_type)
{
    switch (dimensions->Kind) {
    case kNoExpr:
        return element_type;
    case kAnExpr:
        return mArray(dimensions->AnExpr.Expr,
                      mArrayFromExprList(dimensions->AnExpr.Next, element_type));
    default:
        PassFailed("mArrayFromExprList");
    }
}

tTree mTableElementFromExprList(tTree entries, tPosition position, int scope)
{
    if (entries->Kind == kNoExpr) {
        Message("Badly formed table", xxError, position);
        return mTable(position, mNoExpr(), scope, 0);
    }
    if (entries->Kind != kAnExpr)
        PassFailed("mTableElementFromExprList");

    tTree entry = entries->AnExpr.Expr;
    tTree rest = entries->AnExpr.Next;
    if (entry->Kind == kUnBound) {
        Message("Empty braces in table literal", xxError, position);
        return mTable(position, mNoExpr(), scope, 0);
    }
    if (rest->Kind == kNoExpr)
        return mTable(position, entries, scope, AddSymbol(NoIdent));
    return mTableSubscript(position, mTableElementFromExprList(rest, position, scope), entry);
}

tTree CatFieldList(tTree first, tTree suffix)
{
    if (first->Kind == kNoField)
        return suffix;
    if (first->Kind != kAField)
        PassFailed("CatFieldList");

    first->AField.Next = CatFieldList(first->AField.Next, suffix);
    return first;
}
