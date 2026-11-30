/* Type checking, constant evaluation, and semantic helpers. */

#include "TypeChk.h"
#include <stdio.h>
#include <string.h>
#include "Cout.h"
#include "Tree.h"

#include "Positions.h"
#include <stdlib.h>
#include <math.h>

#undef MAX
#define MAX(a, b) ((a > b) ? a : b)

/*{{{  void RetypeConst(int ss,tConstArray src, int ds, tConstArray dest)*/
/* Retype a ConstArray section -
  
     ConstArray values are stored in compiler-endianness, to allow direct
     casting for constant folding/output
  
     To retype, is the endianness of the compiler/target architectures differ,
     we must perform two stages.
  
     1. Copy source to temporary, performing source type endianness swap
	This leaves temporary in target machine endianness
     2. Copy temporary to destination, performing destination type endianness swap
	This converts temporary into correct types, in compiler endianness
  */

void RetypeConst(int ss, tConstArray src, int ds, tConstArray dest)
{
    int sz = (ds > ss) ? ds : ss;
    int i;
    int val = 1;
    bool Compiler_is_LittleEndian = (((char *)&val)[0]) == 1;
    unsigned char tmp[8];

    if ((!IS_Mode(xxLittleEndian) && Compiler_is_LittleEndian) ||
        (IS_Mode(xxLittleEndian) && !Compiler_is_LittleEndian)) {
        for (i = 0; i < sz; ++i)
            tmp[i] = src[i ^ (ss - 1)];
        for (i = 0; i < sz; ++i)
            dest[i] = tmp[i ^ (ds - 1)];
    } else {
        for (i = 0; i < sz; ++i)
            dest[i] = src[i];
    }
}

/*}}}*/
tSymbol FirstFormal, FirstActual, FunctionInlining;

static _Noreturn void PassFailed(const char *routine)
{
    (void)fprintf(stderr, "Error: module TypeChk, routine %s failed\n", routine);
    exit(EXIT_FAILURE);
}

static tTree TypeExprSubList(tTree yyP25);
static void InheritFromSimpleProtocol(tTree yyP47, tTree yyP46);
static void InheritFromFieldList(tTree yyP51, tTree yyP50);
static void InheritAttributes(tTree yyP57, tTree yyP56);
static void TypeCheckAssignList(tTree yyP65, tTree yyP64, tPosition yyP63);
static void TypeCheckAssignFn(tTree yyP68, tTree yyP67, tPosition yyP66);
static void TypeCheckSimpleProtocol(tTree yyP85, tTree yyP84);
static void TypeCheckCaseOutput(tTree yyP94, tTree yyP93, tPosition yyP92);
static void TypeCheckInputSeqProtocol(tTree yyP97, tTree yyP96, tPosition yyP95);
static void TypeCheckOutputSeqProtocol(tTree yyP100, tTree yyP99, tPosition yyP98);
static void DoTypeCheckRetypes(int yyP112, tTree yyP111, int yyP110, tTree yyP109,
                               tPosition yyP108);
static tSymbol WhichUserDataType(tTree yyP114);
static bool SameType(tTree yyP121, tTree yyP120);
static bool CheckValidTag(tTree yyP123, tSymbol yyP122);
static bool SameProtocol(tTree yyP125, tTree yyP124);
static bool IsDataType(tTree yyP132);
static bool CheckChoicesDiffer(tTree yyP138, tTree yyP137);
static bool CheckExprDiffers(tTree yyP141, tTree yyP140, tTree yyP139);
static bool CheckEvalBiIntOp(tTree yyP146);
static bool CheckEvalBiRealOp(tTree yyP147);
static tInt EvalBiIntOp(tPosition yyP160, tTree yyP159, tInt yyP158, tTree yyP157, tInt yyP156);
static int EvalBiBoolOp(tPosition yyP165, tTree yyP164, tInt yyP163, tTree yyP162, tInt yyP161);
static double EvalBiRealMathsOp(tPosition yyP170, tTree yyP169, double yyP168, tTree yyP167,
                                double yyP166);
static int EvalBiRealRelOp(tPosition yyP175, tTree yyP174, double yyP173, tTree yyP172,
                           double yyP171);
static int CountTags(tSymbol yyP204);
static int CountFields(tSymbol yyP205);
static tInt EvalIntBits(tTree yyP206);
static tInt EvalIntMask(tTree yyP209);
static void FillConstArray(tTree yyP221, tTree yyP220, tConstArray yyP219);
static void FillConstFields(tTree yyP225, tTree yyP224, tTree yyP223, tConstArray yyP222);
static tConstArray GetConstArray(tTree EX);
static tConstArray NewConstArray(int yyP238);
static void RangeCheckSubscript(tTree yyP240, tTree yyP239);
static void RangeCheckSlice(tTree yyP243, tTree yyP242, tTree yyP241);
static tTree MakeAddExpr(tTree yyP247, tTree yyP246);
static int CountList(tTree yyP249, tTree yyP248);
static int SizeType(tTree yyP253, tPosition yyP252, bool yyP251, tTree *yyP254);
static int AlignToNext(int yyP256, int yyP255);
static int CalcRecordSize(tTree yyP258, int yyP257);
static int CalcPackedRecordSize(tTree yyP260, int yyP259);
static int CalcRecordOffset(tTree yyP263, tTree yyP262, int yyP261);
static int CalcPackedRecordOffset(tTree yyP266, tTree yyP265, int yyP264);
static tTree SplatSymbolTableFormals(tPosition yyP277, tTree yyP276, tSymbol yyP275, int yyP274,
                                     tTree yyP273);
static tTree AppendSpecList(tTree yyP279, tTree yyP278);
static void UpdateFuncSymbol(tTree yyP280);
static tTree CopyFuncBody(tTree yyP284, tTree yyP283, int yyP282, tSymbol yyP281);
static bool WithinScope(tSymbol yyP286, tSymbol yyP285);
static bool CheckAllDataFields(tTree yyP297);
static bool CheckAllChanFields(tTree yyP298);
static void MarkNonAtomicIfList(tTree IF);

tTree TypeUserDataType(tTree yyP3, tSymbol yyP2, tPosition yyP1)
{

    switch (yyP3->Kind) {
    case kArray:
    case kUserArray: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kUserArray);
            yyV1->UserArray.Expr = yyP3->Array.Expr;
            yyV1->UserArray.Type = yyP3->Array.Type;
            yyV1->UserArray.Pos = yyP1;
            yyV1->UserArray.Sym = yyP2;
            return yyV1;
        }
    }

    case kInt:
    case kUserInt: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kUserInt);
            yyV1->UserInt.Pos = yyP1;
            yyV1->UserInt.Sym = yyP2;
            return yyV1;
        }
    }

    case kInt16:
    case kUserInt16: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kUserInt16);
            yyV1->UserInt16.Pos = yyP1;
            yyV1->UserInt16.Sym = yyP2;
            return yyV1;
        }
    }

    case kInt32:
    case kUserInt32: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kUserInt32);
            yyV1->UserInt32.Pos = yyP1;
            yyV1->UserInt32.Sym = yyP2;
            return yyV1;
        }
    }

    case kInt64:
    case kUserInt64: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kUserInt64);
            yyV1->UserInt64.Pos = yyP1;
            yyV1->UserInt64.Sym = yyP2;
            return yyV1;
        }
    }

    case kReal32:
    case kUserReal32: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kUserReal32);
            yyV1->UserReal32.Pos = yyP1;
            yyV1->UserReal32.Sym = yyP2;
            return yyV1;
        }
    }

    case kReal64:
    case kUserReal64: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kUserReal64);
            yyV1->UserReal64.Pos = yyP1;
            yyV1->UserReal64.Sym = yyP2;
            return yyV1;
        }
    }

    case kByte:
    case kUserByte: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kUserByte);
            yyV1->UserByte.Pos = yyP1;
            yyV1->UserByte.Sym = yyP2;
            return yyV1;
        }
    }

    case kBool:
    case kUserBool: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kUserBool);
            yyV1->UserBool.Pos = yyP1;
            yyV1->UserBool.Sym = yyP2;
            return yyV1;
        }
    }
    }

    {
        Message("Not a valid user data type", xxError, yyP1);
    }
    return yyP3;
}

void TypeFormals(tTree yyP4)
{
    static tTree by = NULL;
    static tTree type = NULL;
    if (Tree_IsType(yyP4, kNoFormal)) {
        return;
    }
    if (yyP4->Kind == kAFormal) {
        if (yyP4->AFormal.By->Kind == kByUndef) {
            if (Tree_IsType(yyP4->AFormal.Type, kUntyped)) {
                {
                    yyP4->AFormal.By = by;
                    yyP4->AFormal.Type = type;
                    SymbolType(yyP4->AFormal.Sym) = type;
                    TypeFormals(yyP4->AFormal.Next);
                }
                return;
            }
        }
        {
            by = yyP4->AFormal.By;
            type = yyP4->AFormal.Type;
            SymbolType(yyP4->AFormal.Sym) = yyP4->AFormal.Type;
            TypeFormals(yyP4->AFormal.Next);
        }
        return;
    };
}

void TypeDecl(tTree yyP6, tTree yyP5)
{
    if (yyP5->Kind == kNoId) {
        return;
    }
    if (yyP5->Kind == kAnId) {
        {
            SymbolType(yyP5->AnId.Sym) = yyP6;
            TypeDecl(yyP6, yyP5->AnId.Next);
        }
        return;
    };
}

tTree TypeAbbrev(tTree yyP9, tTree yyP8, tPosition yyP7)
{
    if (Tree_IsType(yyP9, kUntyped)) {
        return yyP8;
    }
    {
        if (!((IsUserDataType(yyP9))))
            goto try_rule_2;
        {
            if (!((IsUserDataType(yyP8))))
                goto try_rule_2;
            {
                if (!((WhichUserDataType(yyP9) == WhichUserDataType(yyP8))))
                    goto try_rule_2;
            }
        }
    }
    return yyP9;
try_rule_2:;

    {
        if (!((IsUserDataType(yyP8))))
            goto try_rule_3;
        {
            if (!((IsUserDataType(yyP8))))
                goto try_rule_3;
            {
                Message("User type mismatch in abbreviation", xxError, yyP7);
            }
        }
    }
    return yyP9;
try_rule_3:;

    if (Tree_IsType(yyP9, kPrimitive)) {
        if (Tree_IsType(yyP8, kPrimitive)) {
            {
                if (!((SameType(yyP9, yyP8))))
                    goto try_rule_4;
            }
            return yyP9;
        try_rule_4:;
        }
    }
    if (yyP9->Kind == kTimer) {
        if (yyP8->Kind == kTimer) {
            return yyP9;
        }
    }
    if (yyP9->Kind == kChan) {
        if (yyP8->Kind == kChan) {
            {
                if (!(SameProtocol(yyP9->Chan.Protocol, yyP8->Chan.Protocol)))
                    goto try_rule_6;
            }
            return yyP9;
        try_rule_6:;
        }
    }
    if (Tree_IsType(yyP9, kArray)) {
        if (yyP9->Array.Expr->Kind == kUnBound) {
            if (Tree_IsType(yyP8, kArray)) {
                if (yyP8->Array.Expr->Kind == kUnBound) {
                    {
                        yyP9->Array.Type = TypeAbbrev(yyP9->Array.Type, yyP8->Array.Type, yyP7);
                    }
                    return yyP9;
                }
            }
        }
        if (Tree_IsType(yyP8, kArray)) {
            {
                if (!((Tree_IsType(yyP9->Array.Expr, kUnBound))))
                    goto try_rule_8;
                {
                    yyP9->Array.Expr = yyP8->Array.Expr;
                    yyP9->Array.Type = TypeAbbrev(yyP9->Array.Type, yyP8->Array.Type, yyP7);
                }
            }
            return yyP9;
        try_rule_8:;

            {
                if (!((IsConstInt(yyP9->Array.Expr))))
                    goto try_rule_9;
                {
                    if (!((IsConstInt(yyP8->Array.Expr))))
                        goto try_rule_9;
                    {
                        if (!((ValConstInt(yyP9->Array.Expr) == ValConstInt(yyP8->Array.Expr))))
                            goto try_rule_9;
                        {
                            yyP9->Array.Type = TypeAbbrev(yyP9->Array.Type, yyP8->Array.Type, yyP7);
                        }
                    }
                }
            }
            return yyP9;
        try_rule_9:;

            {
                if (!((IsConstInt(yyP9->Array.Expr))))
                    goto try_rule_10;
                {
                    if (!((IsConstInt(yyP8->Array.Expr))))
                        goto try_rule_10;
                    {
                        Message("Array size mismatch in abbreviation", xxError, yyP7);
                        yyP9->Array.Type = TypeAbbrev(yyP9->Array.Type, yyP8->Array.Type, yyP7);
                    }
                }
            }
            return yyP9;
        try_rule_10:;

            {
                yyP9->Array.Type = TypeAbbrev(yyP9->Array.Type, yyP8->Array.Type, yyP7);
            }
            return yyP9;
        }
    }
    {
        Message("Type mismatch in abbreviation", xxError, yyP7);
    }
    return yyP9;
}

tTree TypeSubscript(tTree yyP13, tTree yyP12, tTree yyP11, tPosition yyP10)
{
    if (Tree_IsType(yyP12, kArray)) {
        if (yyP11 == NULL) {
            {
                if (!((!Tree_IsType(ExprType(yyP13), kInt))))
                    goto try_rule_1;
                {
                    Message("Subscript not of type INT", xxError, yyP10);
                }
            }
            return yyP12->Array.Type;
        try_rule_1:;

            {
                RangeCheckSubscript(yyP13, yyP12->Array.Expr);
            }
            return yyP12->Array.Type;
        }
    }
    if (Tree_IsType(yyP12, kUserStructTypes)) {
        if (yyP11 == NULL) {
            {
                Message("Expected field name not an expression", xxError, yyP10);
            }
            return yyP12;
        }
    }
    if (yyP11 == NULL) {
        {
            Message("Subscripted non-array type", xxError, yyP10);
        }
        return yyP12;
    }
    if (yyP11->Kind == kNoField) {
        {
            Message("Invalid field name for this user type", xxError, yyP10);
        }
        return yyP12;
    }
    if (yyP11->Kind == kAField) {
        return yyP11->AField.Type;
    }
    PassFailed("TypeSubscript");
}

tTree TypeRange(tTree yyP17, tTree yyP16, tTree yyP15, tPosition yyP14)
{
    if (Tree_IsType(yyP15, kArray)) {
        {
            {
                RangeCheckSlice(yyP17, yyP16, yyP15->Array.Expr);
            }
            {
                tTree yyV1;
                yyV1 = MakeTree(kArray);
                yyV1->Array.Expr = yyP16;
                yyV1->Array.Type = yyP15->Array.Type;
                return yyV1;
            }
        }
    }
    {
        Message("Took slice of non-array type", xxError, yyP14);
    }
    return yyP15;
}

tTree TypeBinary(tTree yyP21, tTree yyP20, tTree yyP19, tPosition yyP18)
{
    if (Tree_IsType(yyP21, kBool)) {
        if (Tree_IsType(yyP20, kLogOp)) {
            if (Tree_IsType(yyP19, kBool)) {
                {
                    if (!(SameType(yyP21, yyP19)))
                        goto try_rule_1;
                }
                return yyP21;
            try_rule_1:;
            }
        }
        if (Tree_IsType(yyP20, kRelOp)) {
            if (Tree_IsType(yyP19, kBool)) {
                {
                    if (!(SameType(yyP21, yyP19)))
                        goto try_rule_2;
                }
                return yyP21;
            try_rule_2:;
            }
        }
    }
    if (Tree_IsType(yyP21, kByte)) {
        if (Tree_IsType(yyP20, kRelOp)) {
            if (Tree_IsType(yyP19, kByte)) {
                {
                    {
                        if (!(SameType(yyP21, yyP19)))
                            goto try_rule_3;
                    }
                    {
                        tTree yyV1;
                        yyV1 = MakeTree(kBool);
                        return yyV1;
                    }
                }
            try_rule_3:;
            }
        }
    }
    if (Tree_IsType(yyP21, kReal)) {
        if (Tree_IsType(yyP20, kMathsOp)) {
            if (Tree_IsType(yyP19, kReal)) {
                {
                    if (!(SameType(yyP21, yyP19)))
                        goto try_rule_4;
                }
                return yyP21;
            try_rule_4:;
            }
        }
    }
    if (yyP20->Kind == kAfterOp) {
        {
            {
                if (!(IsComputableType(yyP21)))
                    goto try_rule_5;
                {
                    if (!(SameType(yyP21, yyP19)))
                        goto try_rule_5;
                }
            }
            {
                tTree yyV1;
                yyV1 = MakeTree(kBool);
                return yyV1;
            }
        }
    try_rule_5:;
    }
    if (Tree_IsType(yyP21, kNumeric)) {
        if (Tree_IsType(yyP20, kRelOp)) {
            if (Tree_IsType(yyP19, kNumeric)) {
                {
                    {
                        if (!(SameType(yyP21, yyP19)))
                            goto try_rule_6;
                    }
                    {
                        tTree yyV1;
                        yyV1 = MakeTree(kBool);
                        return yyV1;
                    }
                }
            try_rule_6:;
            }
        }
    }
    if (Tree_IsType(yyP20, kMathsOp)) {
        {
            if (!(IsComputableType(yyP21)))
                goto try_rule_7;
            {
                if (!(SameType(yyP21, yyP19)))
                    goto try_rule_7;
            }
        }
        return yyP21;
    try_rule_7:;
    }
    if (Tree_IsType(yyP20, kBitOp)) {
        {
            if (!(IsComputableType(yyP21)))
                goto try_rule_8;
            {
                if (!(SameType(yyP21, yyP19)))
                    goto try_rule_8;
            }
        }
        return yyP21;
    try_rule_8:;
    }
    if (Tree_IsType(yyP20, kClockOp)) {
        {
            if (!(IsComputableType(yyP21)))
                goto try_rule_9;
            {
                if (!(SameType(yyP21, yyP19)))
                    goto try_rule_9;
            }
        }
        return yyP21;
    try_rule_9:;
    }
    if (Tree_IsType(yyP20, kShiftOp)) {
        if (Tree_IsType(yyP19, kInt)) {
            {
                if (!(IsComputableType(yyP21)))
                    goto try_rule_10;
            }
            return yyP21;
        try_rule_10:;
        }
    }
    {
        Message("Type mismatch in binary operation", xxError, yyP18);
    }
    return yyP21;
}

tTree TypeUnary(tTree yyP24, tTree yyP23, tPosition yyP22)
{

    switch (yyP24->Kind) {
    case kSubtract:
        if (Tree_IsType(yyP23, kNumeric)) {
            return yyP23;
        }
        break;
    case kMinus: {
        if (!(IsComputableType(yyP23)))
            goto try_rule_2;
    }
        return yyP23;
    try_rule_2:;

        break;
    case kAdd:
        if (Tree_IsType(yyP23, kNumeric)) {
            return yyP23;
        }
        break;
    case kPlus: {
        if (!(IsComputableType(yyP23)))
            goto try_rule_4;
    }
        return yyP23;
    try_rule_4:;

        break;
    case kNot:
        if (Tree_IsType(yyP23, kBool)) {
            return yyP23;
        }
        break;
    case kSize:
        if (Tree_IsType(yyP23, kArray)) {
            {
                {
                    tTree yyV1;
                    yyV1 = MakeTree(kInt);
                    return yyV1;
                }
            }
        }
        break;
    case kBitNot: {
        if (!(IsComputableType(yyP23)))
            goto try_rule_7;
    }
        return yyP23;
    try_rule_7:;

        break;
    }

    {
        Message("Type mismatch in unary operation", xxError, yyP22);
    }
    return yyP23;
}

static tTree TypeExprSubList(tTree yyP25)
{
    if (yyP25->Kind == kNoExpr) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kNoType);
                return yyV1;
            }
        }
    }
    if (yyP25->Kind == kAnExpr) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kAType);
                yyV1->AType.Next = TypeExprSubList(yyP25->AnExpr.Next);
                yyV1->AType.Type = ExprType(yyP25->AnExpr.Expr);
                return yyV1;
            }
        }
    }
    PassFailed("TypeExprSubList");
}

tTree TypeExprList(tTree yyP26)
{
    if (yyP26->Kind == kNoExpr) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kNoType);
                return yyV1;
            }
        }
    }
    if (yyP26->Kind == kAnExpr) {
        if (yyP26->AnExpr.Next->Kind == kNoExpr) {
            return ExprType(yyP26->AnExpr.Expr);
        }
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kAType);
                yyV1->AType.Next = TypeExprSubList(yyP26->AnExpr.Next);
                yyV1->AType.Type = ExprType(yyP26->AnExpr.Expr);
                return yyV1;
            }
        }
    }
    PassFailed("TypeExprList");
}

tTree TypeTable(tTree yyP29, tTree yyP28, tTree yyP27)
{
    if (yyP29->Kind == kAnExpr) {
        if (yyP27 == NULL) {
            {
                {
                    tTree yyV1;
                    yyV1 = MakeTree(kArray);
                    yyV1->Array.Expr = MakeConstInt(CountList(yyP29->AnExpr.Next, yyP28),
                                                    yyP29->AnExpr.Expr->Expr.Pos);
                    yyV1->Array.Type = yyP28;
                    return yyV1;
                }
            }
        }
        if (yyP27->Kind == kUserArray) {
            {
                if (!((IsConstInt(yyP27->UserArray.Expr))))
                    goto try_rule_2;
                {
                    if (!((ValConstInt(yyP27->UserArray.Expr) ==
                           CountList(yyP29->AnExpr.Next, yyP27->UserArray.Type))))
                        goto try_rule_2;
                }
            }
            return yyP27;
        try_rule_2:;
        }
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kArray);
                yyV1->Array.Expr = MakeConstInt(CountList(yyP29->AnExpr.Next, yyP28),
                                                yyP29->AnExpr.Expr->Expr.Pos);
                yyV1->Array.Type = yyP28;
                return yyV1;
            }
        }
    }
    PassFailed("TypeTable");
}

tTree TypeTableExpr(tTree yyP30)
{
    if (yyP30->Kind == kElementalExpr) {
        if (yyP30->ElementalExpr.Elemental->Kind == kTableExpr) {
            return yyP30->ElementalExpr.Elemental;
        }
    }
    {
        {
            tTree yyV1;
            yyV1 = MakeTree(kTableExpr);
            yyV1->TableExpr.Pos = yyP30->Expr.Pos;
            yyV1->TableExpr.Expr = yyP30;
            yyV1->TableExpr.Sym = AddSymbol(NoIdent);
            return yyV1;
        }
    }
}

tTree TypeString(int yyP33, tTree yyP32, tPosition yyP31)
{
    if (yyP32->Kind == kUserArray) {
        if (Tree_IsType(yyP32->UserArray.Type, kByte)) {
            {
                if (!((IsConstInt(yyP32->UserArray.Expr))))
                    goto try_rule_1;
                {
                    if (!((yyP33 == ValConstInt(yyP32->UserArray.Expr))))
                        goto try_rule_1;
                }
            }
            return yyP32;
        try_rule_1:;
        }
    }
    {
        {
            tTree yyV1;
            yyV1 = MakeTree(kArray);
            yyV1->Array.Expr = MakeConstInt(yyP33, yyP31);
            yyV1->Array.Type = mByte();
            return yyV1;
        }
    }
}

tTree StripTypeList(tTree yyP34)
{
    if (yyP34->Kind == kAType) {
        if (yyP34->AType.Next->Kind == kNoType) {
            return yyP34->AType.Type;
        }
    }
    return yyP34;
}

tTree SynthDefType(tTree yyP37, tTree yyP36, tTree yyP35)
{
    if (Tree_IsType(yyP35, kShiftOp)) {
        return yyP37;
    }
    if (yyP37 == NULL) {
        return yyP36;
    }
    if (yyP36 == NULL) {
        return yyP37;
    }
    if (Tree_IsType(yyP37, kUntyped)) {
        return yyP36;
    }
    if (Tree_IsType(yyP36, kUntyped)) {
        return yyP37;
    }
    return yyP37;
}

tTree SynthDefTableType(tTree yyP38)
{
    if (yyP38 == NULL) {
        return yyP38;
    }
    if (Tree_IsType(yyP38, kUntyped)) {
        return yyP38;
    }
    {
        {
            tTree yyV1;
            yyV1 = MakeTree(kArray);
            {
                tTree yyW1;
                yyW1 = MakeTree(kUnBound);
                yyV1->Array.Expr = yyW1;
                yyW1->UnBound.Pos = NoPosition;
            }
            yyV1->Array.Type = yyP38;
            return yyV1;
        }
    }
}

tTree SynthDefSubscriptType(tTree yyP40, tTree yyP39)
{
    if (yyP40 == NULL) {
        return yyP40;
    }
    if (Tree_IsType(yyP40, kUntyped)) {
        return yyP40;
    }
    if (Tree_IsType(yyP40, kArray)) {
        return yyP40->Array.Type;
    }
    if (yyP39 == NULL) {
        return yyP40;
    }
    if (yyP39->Kind == kAField) {
        return yyP39->AField.Type;
    }
    return NULL;
}

tTree DefaultType(tTree yyP41)
{
    {
        {
            if (!((!IS_Mode(xxUserDataTypes))))
                goto try_rule_1;
        }
        {
            tTree yyV1;
            yyV1 = MakeTree(kInt);
            return yyV1;
        }
    }
try_rule_1:;

    {
        {
            if (!((yyP41->Expr.DefType == NoTree)))
                goto try_rule_2;
        }
        {
            tTree yyV1;
            yyV1 = MakeTree(kInt);
            return yyV1;
        }
    }
try_rule_2:;

    {
        {
            if (!((Tree_IsType(yyP41->Expr.DefType, kUntyped))))
                goto try_rule_3;
        }
        {
            tTree yyV1;
            yyV1 = MakeTree(kInt);
            return yyV1;
        }
    }
try_rule_3:;

    return yyP41->Expr.DefType;
}

tTree InheritLhsType(tTree yyP43, tTree yyP42)
{
    if (yyP43 == NULL) {
        {
            if (!((IS_Mode(xxUserDataTypes))))
                goto try_rule_1;
        }
        return yyP42;
    try_rule_1:;

        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kInt);
                return yyV1;
            }
        }
    }
    if (Tree_IsType(yyP43, kUntyped)) {
        {
            if (!((IS_Mode(xxUserDataTypes))))
                goto try_rule_2;
        }
        return yyP42;
    try_rule_2:;
    }
    if (yyP43->Kind == kUntypedByte) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kByte);
                return yyV1;
            }
        }
    }
    if (Tree_IsType(yyP43, kUntyped)) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kInt);
                return yyV1;
            }
        }
    }
    return yyP43;
}

void InheritFromFormals(tTree yyP45, tTree yyP44)
{
    if (Tree_IsType(yyP45, kDefAProc)) {
        {
            InheritFromFormals(yyP45->DefAProc.Formals, yyP44);
        }
        return;
    }
    if (Tree_IsType(yyP45, kDefAFunc)) {
        {
            InheritFromFormals(yyP45->DefAFunc.Formals, yyP44);
        }
        return;
    }
    if (Tree_IsType(yyP45, kNoFormal)) {
        if (yyP44->Kind == kNoExpr) {
            return;
        }
    }
    if (Tree_IsType(yyP45, kFormals)) {
        if (yyP44->Kind == kNoExpr) {
            return;
        }
    }
    if (yyP45->Kind == kAFormal) {
        if (yyP44->Kind == kAnExpr) {
            {
                yyP44->AnExpr.Expr->Expr.InhType = yyP45->AFormal.Type;
                InheritFromFormals(yyP45->AFormal.Next, yyP44->AnExpr.Next);
            }
            return;
        }
    }
    if (Tree_IsType(yyP45, kNoFormal)) {
        if (yyP44->Kind == kAnExpr) {
            {
                yyP44->AnExpr.Expr->Expr.InhType = NoTree;
                InheritFromFormals(yyP45, yyP44->AnExpr.Next);
            }
            return;
        }
    };
}

static void InheritFromSimpleProtocol(tTree yyP47, tTree yyP46)
{
    if (yyP47->Kind == kSimple) {
        {
            yyP46->Expr.InhType = yyP47->Simple.Type;
        }
        return;
    }
    if (yyP47->Kind == kCounted) {
        if (yyP46->Kind == kCountArray) {
            {
                yyP46->CountArray.InhType = yyP47->Counted.Type;
                yyP46->CountArray.Length->Expr.InhType = yyP47->Counted.Length;
            }
            return;
        }
        {
            yyP46->Expr.InhType = yyP47->Counted.Type;
        }
        return;
    };
}

void InheritFromProtocol(tTree yyP49, tTree yyP48)
{
    if (yyP48->Kind == kNoExpr) {
        return;
    }
    if (yyP49->Kind == kChan) {
        {
            InheritFromProtocol(yyP49->Chan.Protocol, yyP48);
        }
        return;
    }
    if (yyP49->Kind == kNamed) {
        {
            if (!((Tree_IsType(SymbolKind(yyP49->Named.Sym), kDefSeqPro))))
                goto try_rule_3;
            {
                InheritFromProtocol(SymbolKind(yyP49->Named.Sym)->DefSeqPro.SeqProList, yyP48);
            }
        }
        return;
    try_rule_3:;

        {
            if (!((Tree_IsType(SymbolKind(yyP49->Named.Sym), kDefTagPro))))
                goto try_rule_4;
            {
                InheritFromProtocol(SymbolKind(yyP49->Named.Sym)->DefTagPro.TagProList, yyP48);
            }
        }
        return;
    try_rule_4:;
    }
    if (yyP49->Kind == kATagPro) {
        if (yyP48->Kind == kAnExpr) {
            if (yyP48->AnExpr.Expr->Kind == kElementalExpr) {
                if (Tree_IsType(yyP48->AnExpr.Expr->ElementalExpr.Elemental, kIdentifier)) {
                    {
                        if (!((CheckValidTag(
                                yyP49,
                                yyP48->AnExpr.Expr->ElementalExpr.Elemental->Identifier.Sym))))
                            goto try_rule_5;
                        {
                            yyP48->AnExpr.Expr->Expr.InhType = mInt();
                            InheritFromProtocol(
                                SymbolKind(
                                    yyP48->AnExpr.Expr->ElementalExpr.Elemental->Identifier.Sym)
                                    ->ATagPro.SeqProList,
                                yyP48->AnExpr.Next);
                        }
                    }
                    return;
                try_rule_5:;
                }
            }
        }
    }
    if (yyP49->Kind == kASeqPro) {
        if (yyP48->Kind == kAnExpr) {
            {
                InheritFromSimpleProtocol(yyP49->ASeqPro.Protocol, yyP48->AnExpr.Expr);
                InheritFromProtocol(yyP49->ASeqPro.Next, yyP48->AnExpr.Next);
            }
            return;
        }
    }
    if (yyP49->Kind == kSimple) {
        if (yyP48->Kind == kAnExpr) {
            {
                InheritFromSimpleProtocol(yyP49, yyP48->AnExpr.Expr);
                InheritFromProtocol(yyP49, yyP48->AnExpr.Next);
            }
            return;
        }
    }
    if (yyP49->Kind == kCounted) {
        if (yyP48->Kind == kAnExpr) {
            {
                InheritFromSimpleProtocol(yyP49, yyP48->AnExpr.Expr);
                InheritFromProtocol(yyP49, yyP48->AnExpr.Next);
            }
            return;
        }
    }
    if (yyP48->Kind == kAnExpr) {
        {
            yyP48->AnExpr.Expr->Expr.InhType = mInt();
            InheritFromProtocol(yyP49, yyP48->AnExpr.Next);
        }
        return;
    };
}

static void InheritFromFieldList(tTree yyP51, tTree yyP50)
{
    if (yyP51->Kind == kAField) {
        if (yyP50->Kind == kAnExpr) {
            {
                yyP50->AnExpr.Expr->Expr.InhType = yyP51->AField.Type;
                InheritFromFieldList(yyP51->AField.Next, yyP50->AnExpr.Next);
            }
            return;
        }
    }
    if (yyP51->Kind == kNoField) {
        if (yyP50->Kind == kAnExpr) {
            {
                yyP50->AnExpr.Expr->Expr.InhType = NoTree;
                InheritFromFieldList(yyP51, yyP50->AnExpr.Next);
            }
            return;
        }
    }
    return;

    ;
}

void InheritFromTable(tTree yyP53, tTree yyP52)
{
    if (Tree_IsType(yyP53, kArray)) {
        {
            InheritFromType(yyP53->Array.Type, yyP52);
        }
        return;
    }
    if (Tree_IsType(yyP53, kUserDataTypes)) {
        {
            InheritFromFieldList(yyP53->UserDataTypes.FieldList, yyP52);
        }
        return;
    }
    {
        InheritFromType(yyP53, yyP52);
    }
    return;

    ;
}

void InheritFromType(tTree yyP55, tTree yyP54)
{
    if (yyP54->Kind == kNoExpr) {
        return;
    }
    if (yyP55 == NULL) {
        if (yyP54->Kind == kAnExpr) {
            {
                yyP54->AnExpr.Expr->Expr.InhType = NULL;
                InheritFromType(NULL, yyP54->AnExpr.Next);
            }
            return;
        }
    }
    if (yyP55->Kind == kAType) {
        if (yyP54->Kind == kAnExpr) {
            if (yyP54->AnExpr.Expr->Kind == kValof) {
                {
                    yyP54->AnExpr.Expr->Expr.InhType = yyP55;
                }
                return;
            }
            {
                yyP54->AnExpr.Expr->Expr.InhType = yyP55->AType.Type;
                InheritFromType(yyP55->AType.Next, yyP54->AnExpr.Next);
            }
            return;
        }
    }
    if (yyP55->Kind == kNoType) {
        if (yyP54->Kind == kAnExpr) {
            {
                yyP54->AnExpr.Expr->Expr.InhType = NoTree;
                InheritFromType(yyP55, yyP54->AnExpr.Next);
            }
            return;
        }
    }
    if (yyP54->Kind == kAnExpr) {
        {
            yyP54->AnExpr.Expr->Expr.InhType = yyP55;
            InheritFromType(yyP55, yyP54->AnExpr.Next);
        }
        return;
    };
}

static void InheritAttributes(tTree yyP57, tTree yyP56)
{
    Tree_tKind K;
    {
        if (!((Tree_IsType(yyP56, yyP57->Kind))))
            goto try_rule_1;
        {
            K = yyP56->Kind;
            memcpy(yyP56, yyP57, Tree_NodeSize[yyP57->Kind]);
            yyP56->Kind = K;
        }
    }
    return;
try_rule_1:;

    {
        Message("Attempt to inherit attributes from non-parental node", xxError, NoPosition);
    }
    return;

    ;
}

tTree TransformUserLiterals(tTree yyP59, tTree yyP58)
{
    tTree NEW;
    if (Tree_IsType(yyP59, kUserDataTypes)) {
        if (Tree_IsType(yyP58, kTable)) {
            {
                InheritAttributes(yyP58, NEW = MakeTree(kUserLiteral));
                NEW->UserLiteral.Type = CopyTree(yyP59);
            }
            return NEW;
        }
    }
    return yyP58;
}

void TypeCheckAssign(tTree yyP62, tTree yyP61, tPosition yyP60)
{
    if (yyP62->Kind == kAnExpr) {
        if (yyP62->AnExpr.Expr->Kind == kElementalExpr) {
            if (yyP61->Kind == kAnExpr) {
                {
                    if (!((Tree_IsType(ExprType(yyP61->AnExpr.Expr), kAType))))
                        goto try_rule_1;
                    {
                        TypeCheckAssignFn(yyP62, ExprType(yyP61->AnExpr.Expr),
                                          yyP62->AnExpr.Expr->ElementalExpr.Pos);
                    }
                }
                return;
            try_rule_1:;
            }
        }
    }
    {
        TypeCheckAssignList(yyP62, yyP61, yyP60);
    }
    return;

    ;
}

static void TypeCheckAssignList(tTree yyP65, tTree yyP64, tPosition yyP63)
{
    if (yyP65->Kind == kNoExpr) {
        if (yyP64->Kind == kNoExpr) {
            return;
        }
        {
            Message("Too many expressions on assignment RHS", xxError, yyP63);
        }
        return;
    }
    if (yyP64->Kind == kNoExpr) {
        {
            Message("Too few expressions on assignment RHS", xxError, yyP63);
        }
        return;
    }
    if (yyP65->Kind == kAnExpr) {
        if (yyP65->AnExpr.Expr->Kind == kElementalExpr) {
            if (yyP64->Kind == kAnExpr) {
                {
                    if (!((IsChanOrTimerType(ElementType(yyP65->AnExpr.Expr)))))
                        goto try_rule_4;
                    {
                        Message("Cannot assign to channel or timer", xxError,
                                yyP65->AnExpr.Expr->ElementalExpr.Pos);
                        TypeCheckAssignList(yyP65->AnExpr.Next, yyP64->AnExpr.Next,
                                            yyP65->AnExpr.Expr->ElementalExpr.Pos);
                    }
                }
                return;
            try_rule_4:;

                {
                    if (!((Writable(yyP65->AnExpr.Expr->ElementalExpr.Elemental))))
                        goto try_rule_5;
                    {
                        if (!((SameType(ExprType(yyP65->AnExpr.Expr),
                                        ExprType(yyP64->AnExpr.Expr)))))
                            goto try_rule_5;
                        {
                            TypeCheckAssignList(yyP65->AnExpr.Next, yyP64->AnExpr.Next,
                                                yyP65->AnExpr.Expr->ElementalExpr.Pos);
                        }
                    }
                }
                return;
            try_rule_5:;

                {
                    if (!((Writable(yyP65->AnExpr.Expr->ElementalExpr.Elemental))))
                        goto try_rule_6;
                    {
                        Message("Type mismatch during assignment", xxError,
                                yyP65->AnExpr.Expr->ElementalExpr.Pos);
                        TypeCheckAssignList(yyP65->AnExpr.Next, yyP64->AnExpr.Next,
                                            yyP65->AnExpr.Expr->ElementalExpr.Pos);
                    }
                }
                return;
            try_rule_6:;

                {
                    Message("Cannot make assignment to variable", xxError,
                            yyP65->AnExpr.Expr->ElementalExpr.Pos);
                    TypeCheckAssignList(yyP65->AnExpr.Next, yyP64->AnExpr.Next,
                                        yyP65->AnExpr.Expr->ElementalExpr.Pos);
                }
                return;
            }
        }
        if (yyP64->Kind == kAnExpr) {
            {
                Message("LHS must be an assignable variable", xxError, yyP63);
                TypeCheckAssignList(yyP65->AnExpr.Next, yyP64->AnExpr.Next, yyP63);
            }
            return;
        }
    };
}

static void TypeCheckAssignFn(tTree yyP68, tTree yyP67, tPosition yyP66)
{
    if (yyP68->Kind == kNoExpr) {
        if (yyP67->Kind == kNoType) {
            return;
        }
        {
            Message("Too few variables to assign to from function", xxError, yyP66);
        }
        return;
    }
    if (yyP67->Kind == kNoType) {
        {
            Message("Too many variables to assign to from function", xxError, yyP66);
        }
        return;
    }
    if (yyP68->Kind == kAnExpr) {
        if (yyP68->AnExpr.Expr->Kind == kElementalExpr) {
            if (yyP67->Kind == kAType) {
                {
                    if (!((Writable(yyP68->AnExpr.Expr->ElementalExpr.Elemental))))
                        goto try_rule_4;
                    {
                        if (!(SameType(ExprType(yyP68->AnExpr.Expr), yyP67->AType.Type)))
                            goto try_rule_4;
                        {
                            TypeCheckAssignFn(yyP68->AnExpr.Next, yyP67->AType.Next,
                                              yyP68->AnExpr.Expr->ElementalExpr.Pos);
                        }
                    }
                }
                return;
            try_rule_4:;

                {
                    if (!((Writable(yyP68->AnExpr.Expr->ElementalExpr.Elemental))))
                        goto try_rule_5;
                    {
                        Message("Type mismatch during function assignment", xxError,
                                yyP68->AnExpr.Expr->ElementalExpr.Pos);
                        TypeCheckAssignFn(yyP68->AnExpr.Next, yyP67->AType.Next,
                                          yyP68->AnExpr.Expr->ElementalExpr.Pos);
                    }
                }
                return;
            try_rule_5:;

                {
                    Message("Cannot make assignment to variable", xxError,
                            yyP68->AnExpr.Expr->ElementalExpr.Pos);
                    TypeCheckAssignFn(yyP68->AnExpr.Next, yyP67->AType.Next,
                                      yyP68->AnExpr.Expr->ElementalExpr.Pos);
                }
                return;
            }
        }
    };
}

void TypeCheckResults(tTree yyP71, tTree yyP70, tPosition yyP69)
{
    if (yyP71->Kind == kNoType) {
        if (yyP70->Kind == kNoExpr) {
            return;
        }
        {
            Message("Too many expressions in result list", xxError, yyP69);
        }
        return;
    }
    if (yyP70->Kind == kNoExpr) {
        {
            Message("Too few expressions in result list", xxError, yyP69);
        }
        return;
    }
    if (yyP71->Kind == kAType) {
        if (yyP70->Kind == kAnExpr) {
            {
                if (!((SameType(yyP71->AType.Type, ExprType(yyP70->AnExpr.Expr)))))
                    goto try_rule_4;
                {
                    TypeCheckResults(yyP71->AType.Next, yyP70->AnExpr.Next,
                                     yyP70->AnExpr.Expr->Expr.Pos);
                }
            }
            return;
        try_rule_4:;

            {
                Message("Type mismatch in result list", xxError, yyP70->AnExpr.Expr->Expr.Pos);
                TypeCheckResults(yyP71->AType.Next, yyP70->AnExpr.Next,
                                 yyP70->AnExpr.Expr->Expr.Pos);
            }
            return;
        }
    };
}

void TypeCheckParameters(tTree yyP75, tTree yyP74, tPosition yyP73, int yyP72)
{
    if (Tree_IsType(yyP75, kNoFormal)) {
        if (yyP74->Kind == kNoExpr) {
            return;
        }
        {
            Message("Too many parameters", xxError, yyP73);
        }
        return;
    }
    if (yyP74->Kind == kNoExpr) {
        {
            Message("Too few parameters", xxError, yyP73);
        }
        return;
    }
    if (yyP75->Kind == kAFormal) {
        if (yyP75->AFormal.By->Kind == kByRef) {
            if (yyP74->Kind == kAnExpr) {
                if (yyP74->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP74->AnExpr.Expr->ElementalExpr.Elemental, kTable)) {
                        {
                            if (!((Writable(yyP74->AnExpr.Expr->ElementalExpr.Elemental))))
                                goto try_rule_4;
                            {
                                if (!(SameType(yyP75->AFormal.Type, ExprType(yyP74->AnExpr.Expr))))
                                    goto try_rule_4;
                                {
                                    UpdateElementalUsage(
                                        yyP74->AnExpr.Expr->ElementalExpr.Elemental,
                                        yyP75->AFormal.U);
                                    TypeCheckParameters(yyP75->AFormal.Next, yyP74->AnExpr.Next,
                                                        yyP73, yyP72);
                                }
                            }
                        }
                        return;
                    try_rule_4:;
                    }
                    if (Tree_IsType(yyP74->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            if (!((Writable(yyP74->AnExpr.Expr->ElementalExpr.Elemental))))
                                goto try_rule_5;
                            {
                                if (!(SameType(yyP75->AFormal.Type, ExprType(yyP74->AnExpr.Expr))))
                                    goto try_rule_5;
                                {
                                    if (!CheckValofScope(
                                            yyP74->AnExpr.Expr->ElementalExpr.Elemental, yyP72))
                                        Message("Attempted to pass free variable by reference "
                                                "within VALOF",
                                                xxError, yyP73);
                                    UpdateElementalUsage(
                                        yyP74->AnExpr.Expr->ElementalExpr.Elemental,
                                        yyP75->AFormal.U);
                                    TypeCheckParameters(yyP75->AFormal.Next, yyP74->AnExpr.Next,
                                                        yyP73, yyP72);
                                }
                            }
                        }
                        return;
                    try_rule_5:;
                    }
                }
                {
                    if (!(SameType(yyP75->AFormal.Type, ExprType(yyP74->AnExpr.Expr))))
                        goto try_rule_7;
                    {
                        Message("Actual parameter cannot be passed by reference", xxError, yyP73);
                        TypeCheckParameters(yyP75->AFormal.Next, yyP74->AnExpr.Next, yyP73, yyP72);
                    }
                }
                return;
            try_rule_7:;
            }
        }
        if (yyP75->AFormal.By->Kind == kByVal) {
            if (yyP74->Kind == kAnExpr) {
                {
                    if (!(SameType(yyP75->AFormal.Type, ExprType(yyP74->AnExpr.Expr))))
                        goto try_rule_6;
                    {
                        TypeCheckParameters(yyP75->AFormal.Next, yyP74->AnExpr.Next, yyP73, yyP72);
                    }
                }
                return;
            try_rule_6:;
            }
        }
        if (yyP74->Kind == kAnExpr) {
            {
                Message("Actual parameter does not match formal description", xxError,
                        yyP74->AnExpr.Expr->Expr.Pos);
                TypeCheckParameters(yyP75->AFormal.Next, yyP74->AnExpr.Next, yyP73, yyP72);
            }
            return;
        }
    };
}

void UpdateElementalUsage(tTree yyP77, tUsage yyP76)
{
    tUsage tmp;

    switch (yyP77->Kind) {
    case kIdentifier:
    case kUnmappedIdentifier: {
        if (!((Tree_IsType(SymbolKind(yyP77->Identifier.Sym), kAFormal))))
            goto try_rule_1;
        {
            yyP77->Identifier.U = yyP76;
            SymbolKind(yyP77->Identifier.Sym)->AFormal.U =
                UpdateUsage(SymbolKind(yyP77->Identifier.Sym)->AFormal.U, yyP76);
            if (SymbolKind(yyP77->Identifier.Sym)->AFormal.U == xxInOut)
                Message("Passed channel used for both input and output", xxError,
                        yyP77->Identifier.Pos);
        }
    }
        return;
    try_rule_1:;

        {
            if (!((Tree_IsType(SymbolKind(yyP77->Identifier.Sym), kIs))))
                goto try_rule_2;
            {
                yyP77->Identifier.U = yyP76;
                SymbolKind(yyP77->Identifier.Sym)->Is.U =
                    UpdateUsage(SymbolKind(yyP77->Identifier.Sym)->Is.U, yyP76);
                tmp = SymbolKind(yyP77->Identifier.Sym)->Is.U;
                if (tmp == xxInput || tmp == xxOutput || tmp == xxInOut)
                    UpdateElementalUsage(SymbolKind(yyP77->Identifier.Sym)->Is.Elemental, yyP76);
                if (SymbolKind(yyP77->Identifier.Sym)->Is.U == xxInOut)
                    Message("Abbreviated channel used for both input and output",
                            (IS_Mode(xxUsageWarnings)) ? xxWarning : xxError,
                            yyP77->Identifier.Pos);
            }
        }
        return;
    try_rule_2:;

        {
            if (!((Tree_IsType(SymbolKind(yyP77->Identifier.Sym), kAnId))))
                goto try_rule_3;
            {
                yyP77->Identifier.U = yyP76;
                SymbolKind(yyP77->Identifier.Sym)->AnId.U =
                    UpdateUsage(SymbolKind(yyP77->Identifier.Sym)->AnId.U, yyP76);
            }
        }
        return;
    try_rule_3:;

        break;
    case kRange: {
        yyP77->Range.U = yyP76;
        UpdateElementalUsage(yyP77->Range.Next, yyP76);
    }
        return;

    case kSubscript: {
        yyP77->Subscript.U = yyP76;
        UpdateElementalUsage(yyP77->Subscript.Next, yyP76);
    }
        return;

    case kTableRange: {
        yyP77->TableRange.U = yyP76;
        UpdateElementalUsage(yyP77->TableRange.Next, yyP76);
    }
        return;

    case kTableSubscript: {
        yyP77->TableSubscript.U = yyP76;
        UpdateElementalUsage(yyP77->TableSubscript.Next, yyP76);
    }
        return;

    case kTable:
    case kUserLiteral: {
        yyP77->Table.U = yyP76;
        UpdateElementalUsage(yyP77->Table.ExprList, yyP76);
    }
        return;

    case kAnExpr:
        if (yyP77->AnExpr.Expr->Kind == kElementalExpr) {
            {
                UpdateElementalUsage(yyP77->AnExpr.Expr->ElementalExpr.Elemental, yyP76);
                UpdateElementalUsage(yyP77->AnExpr.Next, yyP76);
            }
            return;
        }
        {
            UpdateElementalUsage(yyP77->AnExpr.Next, yyP76);
        }
        return;
    }

    ;
}

void TypeCheckIfList(tTree yyP78)
{
    if (yyP78->Kind == kNoChoice) {
        return;
    }
    if (yyP78->Kind == kAChoice) {
        if (yyP78->AChoice.ExprList->Kind == kAnExpr) {
            if (yyP78->AChoice.ExprList->AnExpr.Next->Kind == kNoExpr) {
                {
                    if (!((Tree_IsType(ExprType(yyP78->AChoice.ExprList->AnExpr.Expr), kBool))))
                        goto try_rule_2;
                    {
                        TypeCheckIfList(yyP78->AChoice.Next);
                    }
                }
                return;
            try_rule_2:;

                {
                    Message("Conditional not of type BOOL", xxError,
                            yyP78->AChoice.ExprList->AnExpr.Expr->Expr.Pos);
                    TypeCheckIfList(yyP78->AChoice.Next);
                }
                return;
            }
        }
    }
    if (yyP78->Kind == kANewIf) {
        if (yyP78->ANewIf.IfType->Kind == kIf) {
            {
                TypeCheckIfList(yyP78->ANewIf.IfType->If.ChoiceList);
                TypeCheckIfList(yyP78->ANewIf.Next);
            }
            return;
        }
        if (yyP78->ANewIf.IfType->Kind == kIfRep) {
            {
                TypeCheckIfList(yyP78->ANewIf.IfType->IfRep.ChoiceList);
                TypeCheckIfList(yyP78->ANewIf.Next);
            }
            return;
        }
    };
}

void TypeCheckTimerInput(tTree yyP80, tPosition yyP79)
{
    if (yyP80->Kind == kAnExpr) {
        if (yyP80->AnExpr.Next->Kind == kNoExpr) {
            if (yyP80->AnExpr.Expr->Kind == kElementalExpr) {
                {
                    if (!((Writable(yyP80->AnExpr.Expr->ElementalExpr.Elemental))))
                        goto try_rule_1;
                    {
                        if (!((Tree_IsType(ExprType(yyP80->AnExpr.Expr), kInt))))
                            goto try_rule_1;
                    }
                }
                return;
            try_rule_1:;
            }
            {
                Message("Timer input not to writable INT variable", xxError,
                        yyP80->AnExpr.Expr->Expr.Pos);
            }
            return;
        }
        {
            Message("Only single input allowed from TIMER", xxError, yyP79);
        }
        return;
    }
    if (yyP80->Kind == kNoExpr) {
        {
            Message("Missing variable for timer input", xxError, yyP79);
        }
        return;
    };
}

void TypeCheckInputProtocol(tTree yyP83, tTree yyP82, tPosition yyP81)
{
    if (yyP83->Kind == kAny) {
        if (yyP82->Kind == kAnExpr) {
            if (yyP82->AnExpr.Next->Kind == kNoExpr) {
                if (yyP82->AnExpr.Expr->Kind == kElementalExpr) {
                    {
                        if (!((Writable(yyP82->AnExpr.Expr->ElementalExpr.Elemental))))
                            goto try_rule_1;
                    }
                    return;
                try_rule_1:;
                }
                if (yyP82->AnExpr.Expr->Kind == kCountArray) {
                    if (yyP82->AnExpr.Expr->CountArray.Length->Kind == kElementalExpr) {
                        if (yyP82->AnExpr.Expr->CountArray.Expr->Kind == kElementalExpr) {
                            {
                                if (!((Writable(yyP82->AnExpr.Expr->CountArray.Length->ElementalExpr
                                                    .Elemental))))
                                    goto try_rule_3;
                                {
                                    if (!((Writable(yyP82->AnExpr.Expr->CountArray.Expr
                                                        ->ElementalExpr.Elemental))))
                                        goto try_rule_3;
                                    {
                                        if (!((Tree_IsType(
                                                yyP82->AnExpr.Expr->CountArray.Expr->ElementalExpr
                                                    .Elemental->Element.SynType,
                                                kArray))))
                                            goto try_rule_3;
                                    }
                                }
                            }
                            return;
                        try_rule_3:;
                        }
                    }
                }
                {
                    Message("Input variable not writable", xxError, yyP82->AnExpr.Expr->Expr.Pos);
                }
                return;
            }
            if (yyP82->AnExpr.Expr->Kind == kElementalExpr) {
                {
                    if (!((Writable(yyP82->AnExpr.Expr->ElementalExpr.Elemental))))
                        goto try_rule_2;
                    {
                        TypeCheckInputProtocol(yyP83, yyP82->AnExpr.Next,
                                               yyP82->AnExpr.Expr->ElementalExpr.Pos);
                    }
                }
                return;
            try_rule_2:;
            }
            if (yyP82->AnExpr.Expr->Kind == kCountArray) {
                if (yyP82->AnExpr.Expr->CountArray.Length->Kind == kElementalExpr) {
                    if (yyP82->AnExpr.Expr->CountArray.Expr->Kind == kElementalExpr) {
                        {
                            if (!((Writable(yyP82->AnExpr.Expr->CountArray.Length->ElementalExpr
                                                .Elemental))))
                                goto try_rule_4;
                            {
                                if (!((Writable(yyP82->AnExpr.Expr->CountArray.Expr->ElementalExpr
                                                    .Elemental))))
                                    goto try_rule_4;
                                {
                                    if (!((Tree_IsType(
                                            yyP82->AnExpr.Expr->CountArray.Expr->ElementalExpr
                                                .Elemental->Element.SynType,
                                            kArray))))
                                        goto try_rule_4;
                                    {
                                        TypeCheckInputProtocol(yyP83, yyP82->AnExpr.Next,
                                                               yyP82->AnExpr.Expr->CountArray.Pos);
                                    }
                                }
                            }
                        }
                        return;
                    try_rule_4:;
                    }
                }
            }
            {
                Message("Input variable not writable", xxError, yyP82->AnExpr.Expr->Expr.Pos);
                TypeCheckInputProtocol(yyP83, yyP82->AnExpr.Next, yyP82->AnExpr.Expr->Expr.Pos);
            }
            return;
        }
    }
    if (yyP82->Kind == kNoExpr) {
        {
            Message("No expression list present for channel input", xxError, yyP81);
        }
        return;
    }
    if (yyP83->Kind == kNamed) {
        {
            if (!((Tree_IsType(SymbolKind(yyP83->Named.Sym), kDefSeqPro))))
                goto try_rule_8;
            {
                TypeCheckInputSeqProtocol(SymbolKind(yyP83->Named.Sym)->DefSeqPro.SeqProList, yyP82,
                                          yyP81);
            }
        }
        return;
    try_rule_8:;

        {
            Message("Invalid form of variant protocol input", xxError, yyP81);
        }
        return;
    }
    if (yyP82->Kind == kAnExpr) {
        if (yyP82->AnExpr.Next->Kind == kNoExpr) {
            if (yyP82->AnExpr.Expr->Kind == kElementalExpr) {
                {
                    if (!((Writable(yyP82->AnExpr.Expr->ElementalExpr.Elemental))))
                        goto try_rule_10;
                    {
                        TypeCheckSimpleProtocol(yyP83, yyP82->AnExpr.Expr);
                    }
                }
                return;
            try_rule_10:;
            }
            if (yyP82->AnExpr.Expr->Kind == kCountArray) {
                if (yyP82->AnExpr.Expr->CountArray.Length->Kind == kElementalExpr) {
                    if (yyP82->AnExpr.Expr->CountArray.Expr->Kind == kElementalExpr) {
                        {
                            if (!((Writable(yyP82->AnExpr.Expr->CountArray.Length->ElementalExpr
                                                .Elemental))))
                                goto try_rule_11;
                            {
                                if (!((Writable(yyP82->AnExpr.Expr->CountArray.Expr->ElementalExpr
                                                    .Elemental))))
                                    goto try_rule_11;
                                {
                                    TypeCheckSimpleProtocol(yyP83, yyP82->AnExpr.Expr);
                                }
                            }
                        }
                        return;
                    try_rule_11:;
                    }
                }
            }
            {
                Message("Input item not assignable", xxError, yyP82->AnExpr.Expr->Expr.Pos);
            }
            return;
        }
        {
            Message("Too many inputs for a channel with a simple protocol", xxError,
                    yyP82->AnExpr.Expr->Expr.Pos);
        }
        return;
    };
}

static void TypeCheckSimpleProtocol(tTree yyP85, tTree yyP84)
{
    if (yyP85->Kind == kSimple) {
        if (yyP84->Kind == kCountArray) {
            {
                Message("Protocol does not expect a counted array", xxError, yyP84->CountArray.Pos);
            }
            return;
        }
        {
            if (!(SameType(yyP85->Simple.Type, ExprType(yyP84))))
                goto try_rule_2;
        }
        return;
    try_rule_2:;

        {
            Message("Variable is not of correct type for protocol", xxError, yyP84->Expr.Pos);
        }
        return;
    }
    if (yyP85->Kind == kCounted) {
        if (yyP84->Kind == kCountArray) {
            {
                if (!((SameType(yyP85->Counted.Length, ExprType(yyP84->CountArray.Length)))))
                    goto try_rule_4;
                {
                    if (!((SameType(yyP85->Counted.Type, ExprType(yyP84->CountArray.Expr)))))
                        goto try_rule_4;
                }
            }
            return;
        try_rule_4:;

            {
                Message("Counted array expression types do not match protocol", xxError,
                        yyP84->CountArray.Pos);
            }
            return;
        }
        {
            if (!((SameType(yyP85->Counted.Type, ExprType(yyP84)))))
                goto try_rule_6;
        }
        return;
    try_rule_6:;

        {
            Message("Output expression does not match protocol", xxError, yyP84->Expr.Pos);
        }
        return;
    };
}

void TypeCheckOutputProtocol(tTree yyP88, tTree yyP87, tPosition yyP86)
{
    if (yyP88->Kind == kAny) {
        if (yyP87->Kind == kAnExpr) {
            if (yyP87->AnExpr.Next->Kind == kNoExpr) {
                return;
            }
            {
                TypeCheckOutputProtocol(yyP88, yyP87->AnExpr.Next, yyP87->AnExpr.Expr->Expr.Pos);
            }
            return;
        }
    }
    if (yyP87->Kind == kNoExpr) {
        {
            Message("No expression list present for channel output", xxError, yyP86);
        }
        return;
    }
    if (yyP88->Kind == kNamed) {
        {
            if (!((Tree_IsType(SymbolKind(yyP88->Named.Sym), kDefSeqPro))))
                goto try_rule_4;
            {
                TypeCheckOutputSeqProtocol(SymbolKind(yyP88->Named.Sym)->DefSeqPro.SeqProList,
                                           yyP87, yyP86);
            }
        }
        return;
    try_rule_4:;

        {
            if (!((Tree_IsType(SymbolKind(yyP88->Named.Sym), kDefTagPro))))
                goto try_rule_5;
            {
                TypeCheckCaseOutput(SymbolKind(yyP88->Named.Sym)->DefTagPro.TagProList, yyP87,
                                    yyP86);
            }
        }
        return;
    try_rule_5:;

        {
            Message("Not a valid named", xxError, yyP86);
        }
        return;
    }
    if (yyP87->Kind == kAnExpr) {
        if (yyP87->AnExpr.Next->Kind == kNoExpr) {
            {
                TypeCheckSimpleProtocol(yyP88, yyP87->AnExpr.Expr);
            }
            return;
        }
        {
            Message("Too many outputs for a channel with a simple protocol", xxError,
                    yyP87->AnExpr.Expr->Expr.Pos);
        }
        return;
    };
}

void TypeCheckCaseInputs(tTree yyP91, tTree yyP90, tPosition yyP89)
{
    if (yyP90->Kind == kNoCase) {
        return;
    }
    if (yyP90->Kind == kACase) {
        if (yyP90->ACase.ExprList->Kind == kAnExpr) {
            if (yyP90->ACase.ExprList->AnExpr.Expr->Kind == kElementalExpr) {
                if (Tree_IsType(yyP90->ACase.ExprList->AnExpr.Expr->ElementalExpr.Elemental,
                                kIdentifier)) {
                    {
                        if (!((CheckValidTag(yyP91,
                                             yyP90->ACase.ExprList->AnExpr.Expr->ElementalExpr
                                                 .Elemental->Identifier.Sym))))
                            goto try_rule_2;
                        {
                            TypeCheckInputSeqProtocol(
                                SymbolKind(yyP90->ACase.ExprList->AnExpr.Expr->ElementalExpr
                                               .Elemental->Identifier.Sym)
                                    ->ATagPro.SeqProList,
                                yyP90->ACase.ExprList->AnExpr.Next, yyP89);
                            TypeCheckCaseInputs(yyP91, yyP90->ACase.Next, yyP89);
                        }
                    }
                    return;
                try_rule_2:;
                }
            }
            {
                Message("Variant tag is not valid for this protocol", xxError,
                        yyP90->ACase.ExprList->AnExpr.Expr->Expr.Pos);
                TypeCheckCaseInputs(yyP91, yyP90->ACase.Next, yyP89);
            }
            return;
        }
        if (yyP90->ACase.ExprList->Kind == kNoExpr) {
            {
                Message("Cased input missing variant protocol", xxError, yyP89);
                TypeCheckCaseInputs(yyP91, yyP90->ACase.Next, yyP89);
            }
            return;
        }
    };
}

static void TypeCheckCaseOutput(tTree yyP94, tTree yyP93, tPosition yyP92)
{
    if (yyP93->Kind == kAnExpr) {
        if (yyP93->AnExpr.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(yyP93->AnExpr.Expr->ElementalExpr.Elemental, kIdentifier)) {
                {
                    if (!((CheckValidTag(
                            yyP94, yyP93->AnExpr.Expr->ElementalExpr.Elemental->Identifier.Sym))))
                        goto try_rule_1;
                    {
                        TypeCheckOutputSeqProtocol(
                            SymbolKind(yyP93->AnExpr.Expr->ElementalExpr.Elemental->Identifier.Sym)
                                ->ATagPro.SeqProList,
                            yyP93->AnExpr.Next, yyP92);
                    }
                }
                return;
            try_rule_1:;
            }
        }
        {
            Message("Variant tag is not valid for this protocol", xxError,
                    yyP93->AnExpr.Expr->Expr.Pos);
        }
        return;
    }
    if (yyP93->Kind == kNoExpr) {
        {
            Message("Cased output missing variant protocol", xxError, yyP92);
        }
        return;
    };
}

static void TypeCheckInputSeqProtocol(tTree yyP97, tTree yyP96, tPosition yyP95)
{
    if (yyP97->Kind == kNoSeqPro) {
        if (yyP96->Kind == kNoExpr) {
            return;
        }
        if (yyP96->Kind == kAnExpr) {
            {
                Message("Too many input expressions for channel protocol", xxError,
                        yyP96->AnExpr.Expr->Expr.Pos);
            }
            return;
        }
    }
    if (yyP96->Kind == kNoExpr) {
        {
            Message("Too few input expressions for channel protocol", xxError, yyP95);
        }
        return;
    }
    if (yyP97->Kind == kASeqPro) {
        if (yyP96->Kind == kAnExpr) {
            if (yyP96->AnExpr.Expr->Kind == kElementalExpr) {
                {
                    if (!((Writable(yyP96->AnExpr.Expr->ElementalExpr.Elemental))))
                        goto try_rule_4;
                    {
                        TypeCheckSimpleProtocol(yyP97->ASeqPro.Protocol, yyP96->AnExpr.Expr);
                        TypeCheckInputSeqProtocol(yyP97->ASeqPro.Next, yyP96->AnExpr.Next,
                                                  yyP96->AnExpr.Expr->ElementalExpr.Pos);
                    }
                }
                return;
            try_rule_4:;
            }
            if (yyP96->AnExpr.Expr->Kind == kCountArray) {
                {
                    TypeCheckSimpleProtocol(yyP97->ASeqPro.Protocol, yyP96->AnExpr.Expr);
                    TypeCheckInputSeqProtocol(yyP97->ASeqPro.Next, yyP96->AnExpr.Next,
                                              yyP96->AnExpr.Expr->CountArray.Pos);
                }
                return;
            }
            {
                Message("Not an assignable expression", xxError, yyP96->AnExpr.Expr->Expr.Pos);
                TypeCheckInputSeqProtocol(yyP97->ASeqPro.Next, yyP96->AnExpr.Next,
                                          yyP96->AnExpr.Expr->Expr.Pos);
            }
            return;
        }
    };
}

static void TypeCheckOutputSeqProtocol(tTree yyP100, tTree yyP99, tPosition yyP98)
{
    if (yyP100->Kind == kNoSeqPro) {
        if (yyP99->Kind == kNoExpr) {
            return;
        }
        if (yyP99->Kind == kAnExpr) {
            {
                Message("Too many output expressions for channel protocol", xxError,
                        yyP99->AnExpr.Expr->Expr.Pos);
            }
            return;
        }
    }
    if (yyP99->Kind == kNoExpr) {
        {
            Message("Too few output expressions for channel protocol", xxError, yyP98);
        }
        return;
    }
    if (yyP100->Kind == kASeqPro) {
        if (yyP99->Kind == kAnExpr) {
            {
                TypeCheckSimpleProtocol(yyP100->ASeqPro.Protocol, yyP99->AnExpr.Expr);
                TypeCheckOutputSeqProtocol(yyP100->ASeqPro.Next, yyP99->AnExpr.Next,
                                           yyP99->AnExpr.Expr->Expr.Pos);
            }
            return;
        }
    };
}

void TypeCheckCaseList(tTree yyP103, tTree yyP102, bool yyP101)
{
    if (yyP102->Kind == kNoChoice) {
        return;
    }
    if (yyP102->Kind == kAChoice) {
        if (yyP102->AChoice.ExprList->Kind == kAnExpr) {
            if (yyP102->AChoice.ExprList->AnExpr.Next->Kind == kNoExpr) {
                if (yyP102->AChoice.ExprList->AnExpr.Expr->Kind == kDefault) {
                    if (yyP101 == false) {
                        {
                            TypeCheckCaseList(yyP103, yyP102->AChoice.Next, true);
                        }
                        return;
                    }
                    {
                        Message("Multiple ELSE options in selection", xxError,
                                yyP102->AChoice.ExprList->AnExpr.Expr->Default.Pos);
                    }
                    return;
                }
            }
            {
                CountList(yyP102->AChoice.ExprList, yyP103);
                TypeCheckCaseList(yyP103, yyP102->AChoice.Next, yyP101);
                if (!ConstFlag(yyP102->AChoice.ExprList->ExprList))
                    Message("CASE options must be constant", xxError,
                            yyP102->AChoice.ExprList->AnExpr.Expr->Expr.Pos);
                if (!(Tree_IsType(ExprListType(yyP102->AChoice.ExprList), kInteger) ||
                      Tree_IsType(ExprListType(yyP102->AChoice.ExprList), kByte) ||
                      Tree_IsType(ExprListType(yyP102->AChoice.ExprList), kBool)))
                    Message("CASE options must be integer or BYTE (or BOOL)", xxError,
                            yyP102->AChoice.ExprList->AnExpr.Expr->Expr.Pos);
                else if (!CheckChoicesDiffer(yyP102->AChoice.ExprList, yyP102->AChoice.Next))
                    Message("CASE options must be distinct", xxError,
                            yyP102->AChoice.ExprList->AnExpr.Expr->Expr.Pos);
            }
            return;
        }
    };
}

void TypeCheckRetypes(tTree yyP107, tTree yyP106, tTree yyP105, tPosition yyP104)
{
    int LS, RS;
    if (yyP107->Kind == kReshapes) {
        {
            tTree yyV1;
            tTree yyV2;
            {
                LS = SizeType(yyP106, yyP104, true, &yyV1);
                RS = SizeType(yyP105, yyP104, false, &yyV2);
                if (!((LS >= 0)))
                    goto try_rule_1;
                {
                    DoTypeCheckRetypes(LS, yyV1, RS, yyV2, yyP104);
                }
            }
            return;
        }
    try_rule_1:;

        return;
    }
    {
        tTree yyV1;
        tTree yyV2;
        {
            LS = SizeType(yyP106, yyP104, true, &yyV1);
            RS = SizeType(yyP105, yyP104, false, &yyV2);
            DoTypeCheckRetypes(LS, yyV1, RS, yyV2, yyP104);
        }
        return;
    }

    ;
}

static void DoTypeCheckRetypes(int yyP112, tTree yyP111, int yyP110, tTree yyP109, tPosition yyP108)
{
    if (yyP110 == -1) {
        return;
    }
    {
        if (!((yyP109 != NoTree)))
            goto try_rule_2;
    }
    return;
try_rule_2:;

    if (yyP111 == NULL) {
        if (yyP109 == NULL) {
            {
                if (!((yyP112 == yyP110)))
                    goto try_rule_3;
            }
            return;
        try_rule_3:;

            {
                Message("Size of retype does not match expression size", xxError, yyP108);
            }
            return;
        }
    }
    if (yyP109 == NULL) {
        {
            if (!(((yyP110 % yyP112) == 0)))
                goto try_rule_5;
            {
                yyP111->Array.Expr = MakeConstInt(yyP110 / yyP112, yyP108);
            }
        }
        return;
    try_rule_5:;

        {
            Message("Size of retype cannot match expression size", xxError, yyP108);
        }
        return;
    };
}

bool IsUserDataType(tTree yyP113)
{
    if (yyP113 == NULL) {
        {
            return false;
        }
    }

    switch (yyP113->Kind) {
    case kUserStructTypes:
    case kUserDataTypes:
    case kUserRecord:
    case kUserPackedRecord:
    case kUserUnion:
    case kUserChanRecord:
        return true;

    case kUserArray:
        return true;

    case kUserInt:
        return true;

    case kUserInt16:
        return true;

    case kUserInt32:
        return true;

    case kUserInt64:
        return true;

    case kUserReal32:
        return true;

    case kUserReal64:
        return true;

    case kUserByte:
        return true;

    case kUserBool:
        return true;
    }

    return false;
}

static tSymbol WhichUserDataType(tTree yyP114)
{
    if (yyP114 == NULL) {
        return NoSymbol;
    }

    switch (yyP114->Kind) {
    case kUserStructTypes:
    case kUserDataTypes:
    case kUserRecord:
    case kUserPackedRecord:
    case kUserUnion:
    case kUserChanRecord:
        return yyP114->UserStructTypes.Sym;

    case kUserArray:
        return yyP114->UserArray.Sym;

    case kUserInt:
        return yyP114->UserInt.Sym;

    case kUserInt16:
        return yyP114->UserInt16.Sym;

    case kUserInt32:
        return yyP114->UserInt32.Sym;

    case kUserInt64:
        return yyP114->UserInt64.Sym;

    case kUserReal32:
        return yyP114->UserReal32.Sym;

    case kUserReal64:
        return yyP114->UserReal64.Sym;

    case kUserByte:
        return yyP114->UserByte.Sym;

    case kUserBool:
        return yyP114->UserBool.Sym;
    }

    return NoSymbol;
}

bool IsComputableType(tTree yyP115)
{
    if (Tree_IsType(yyP115, kInteger)) {
        return true;
    }
    if (Tree_IsType(yyP115, kByte)) {
        {
            if (!((IS_Mode(xxUserDataTypes))))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;
    }
    return false;
}

bool SameBaseType(tTree yyP117, tTree yyP116)
{
    if (Tree_IsType(yyP117, kArray)) {
        {
            if (!(SameBaseType(yyP117->Array.Type, yyP116)))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;
    }
    if (Tree_IsType(yyP116, kArray)) {
        {
            if (!(SameBaseType(yyP117, yyP116->Array.Type)))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;
    }
    {
        if (!(SameType(yyP117, yyP116)))
            goto try_rule_3;
    }
    return true;
try_rule_3:;

    return false;
}

bool SameUnderlyingType(tTree yyP119, tTree yyP118)
{

    switch (yyP119->Kind) {
    case kInt16:
    case kUserInt16:
        if (Tree_IsType(yyP118, kInt16)) {
            return true;
        }
        break;
    case kInt32:
    case kUserInt32:
        if (Tree_IsType(yyP118, kInt32)) {
            return true;
        }
        break;
    case kInt64:
    case kUserInt64:
        if (Tree_IsType(yyP118, kInt64)) {
            return true;
        }
        break;
    case kInt:
    case kUserInt:
        if (Tree_IsType(yyP118, kInt)) {
            return true;
        }
        break;
    case kBool:
    case kUserBool:
        if (Tree_IsType(yyP118, kBool)) {
            return true;
        }
        break;
    case kReal32:
    case kUserReal32:
        if (Tree_IsType(yyP118, kReal32)) {
            return true;
        }
        break;
    case kReal64:
    case kUserReal64:
        if (Tree_IsType(yyP118, kReal64)) {
            return true;
        }
        break;
    case kByte:
    case kUserByte:
        if (Tree_IsType(yyP118, kByte)) {
            return true;
        }
        break;
    case kTimer:
        if (yyP118->Kind == kTimer) {
            return true;
        }
        break;
    case kChan:
        if (yyP118->Kind == kChan) {
            {
                if (!(SameProtocol(yyP119->Chan.Protocol, yyP118->Chan.Protocol)))
                    goto try_rule_10;
            }
            return true;
        try_rule_10:;
        }
        break;
    case kArray:
    case kUserArray:
        if (yyP119->Array.Expr->Kind == kUnBound) {
            if (Tree_IsType(yyP118, kArray)) {
                {
                    if (!(SameType(yyP119->Array.Type, yyP118->Array.Type)))
                        goto try_rule_11;
                }
                return true;
            try_rule_11:;

                {
                    return false;
                }
            }
        }
        if (Tree_IsType(yyP118, kArray)) {
            {
                if (!((IsConstInt(yyP119->Array.Expr))))
                    goto try_rule_13;
                {
                    if (!((IsConstInt(yyP118->Array.Expr))))
                        goto try_rule_13;
                    {
                        if (!((ValConstInt(yyP119->Array.Expr) == ValConstInt(yyP118->Array.Expr))))
                            goto try_rule_13;
                        {
                            if (!(SameType(yyP119->Array.Type, yyP118->Array.Type)))
                                goto try_rule_13;
                        }
                    }
                }
            }
            return true;
        try_rule_13:;

            {
                if (!((!IsConstInt(yyP118->Array.Expr))))
                    goto try_rule_14;
                {
                    if (!(SameType(yyP119->Array.Type, yyP118->Array.Type)))
                        goto try_rule_14;
                }
            }
            return true;
        try_rule_14:;

            {
                if (!((!IsConstInt(yyP119->Array.Expr))))
                    goto try_rule_15;
                {
                    if (!(SameType(yyP119->Array.Type, yyP118->Array.Type)))
                        goto try_rule_15;
                }
            }
            return true;
        try_rule_15:;
        }
        break;
    }

    return false;
}

static bool SameType(tTree yyP121, tTree yyP120)
{
    tSymbol S1 = NoSymbol, S2 = NoSymbol;
    {
        if (!(((S1 = WhichUserDataType(yyP121)) != NoSymbol)))
            goto try_rule_1;
        {
            if (!(((S2 = WhichUserDataType(yyP120)) != NoSymbol)))
                goto try_rule_1;
            {
                if (!((S1 == S2)))
                    goto try_rule_1;
            }
        }
    }
    return true;
try_rule_1:;

    {
        if (!((S1 != NoSymbol)))
            goto try_rule_2;
        {
            return false;
        }
    }
try_rule_2:;

    {
        if (!((S2 != NoSymbol)))
            goto try_rule_3;
        {
            return false;
        }
    }
try_rule_3:;

    {
        if (!(SameUnderlyingType(yyP121, yyP120)))
            goto try_rule_4;
    }
    return true;
try_rule_4:;

    return false;
}

static bool CheckValidTag(tTree yyP123, tSymbol yyP122)
{
    if (yyP123->Kind == kATagPro) {
        {
            if (!((yyP123->ATagPro.Sym == yyP122)))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;

        {
            if (!(CheckValidTag(yyP123->ATagPro.Next, yyP122)))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;
    }
    return false;
}

static bool SameProtocol(tTree yyP125, tTree yyP124)
{
    if (yyP125->Kind == kAny) {
        return true;
    }
    if (yyP124->Kind == kAny) {
        return true;
    }
    if (yyP125->Kind == kNamed) {
        if (yyP124->Kind == kNamed) {
            {
                if (!((yyP125->Named.Sym == yyP124->Named.Sym)))
                    goto try_rule_3;
            }
            return true;
        try_rule_3:;
        }
    }
    if (yyP125->Kind == kSimple) {
        if (yyP124->Kind == kSimple) {
            {
                if (!(SameType(yyP125->Simple.Type, yyP124->Simple.Type)))
                    goto try_rule_4;
            }
            return true;
        try_rule_4:;
        }
    }
    if (yyP125->Kind == kCounted) {
        if (yyP124->Kind == kCounted) {
            {
                if (!(SameType(yyP125->Counted.Length, yyP124->Counted.Length)))
                    goto try_rule_5;
                {
                    if (!(SameType(yyP125->Counted.Type, yyP124->Counted.Type)))
                        goto try_rule_5;
                }
            }
            return true;
        try_rule_5:;
        }
    }
    return false;
}

bool CheckWritable(tTree yyP126)
{
    if (yyP126->Kind == kAnId) {
        return true;
    }
    if (yyP126->Kind == kAFormal) {
        if (yyP126->AFormal.By->Kind == kByRef) {
            return true;
        }
    }
    if (yyP126->Kind == kIs) {
        return true;
    }
    if (Tree_IsType(yyP126, kRetypes)) {
        return true;
    }
    return false;
}

bool CheckWritableExprList(tTree yyP127)
{
    if (yyP127->Kind == kNoExpr) {
        return true;
    }
    if (yyP127->Kind == kAnExpr) {
        if (yyP127->AnExpr.Expr->Kind == kElementalExpr) {
            return CheckWritableExprList(yyP127->AnExpr.Next) &&
                   Writable(yyP127->AnExpr.Expr->ElementalExpr.Elemental);
        }
        return false;
    }
    PassFailed("CheckWritableExprList");
}

bool CheckForVals(tTree yyP128)
{
    if (Tree_IsType(yyP128, kNoFormal)) {
        return true;
    }
    if (yyP128->Kind == kAFormal) {
        if (yyP128->AFormal.By->Kind == kByVal) {
            {
                if (!(CheckForVals(yyP128->AFormal.Next)))
                    goto try_rule_2;
            }
            return true;
        try_rule_2:;
        }
    }
    return false;
}

bool CheckValofScope(tTree yyP130, int yyP129)
{
    if (yyP130->Kind == kNoExpr) {
        return true;
    }
    if (yyP130->Kind == kAnExpr) {
        if (yyP130->AnExpr.Expr->Kind == kElementalExpr) {
            {
                if (!(CheckValofScope(yyP130->AnExpr.Expr->ElementalExpr.Elemental, yyP129)))
                    goto try_rule_2;
                {
                    if (!(CheckValofScope(yyP130->AnExpr.Next, yyP129)))
                        goto try_rule_2;
                }
            }
            return true;
        try_rule_2:;

            {
                return false;
            }
        }
        if (yyP130->AnExpr.Expr->Kind == kCountArray) {
            if (yyP130->AnExpr.Expr->CountArray.Length->Kind == kElementalExpr) {
                if (yyP130->AnExpr.Expr->CountArray.Expr->Kind == kElementalExpr) {
                    {
                        if (!(CheckValofScope(
                                yyP130->AnExpr.Expr->CountArray.Expr->ElementalExpr.Elemental,
                                yyP129)))
                            goto try_rule_4;
                        {
                            if (!(CheckValofScope(yyP130->AnExpr.Next, yyP129)))
                                goto try_rule_4;
                        }
                    }
                    return true;
                try_rule_4:;

                    {
                        return false;
                    }
                }
            }
        }
        {
            if (!(CheckValofScope(yyP130->AnExpr.Next, yyP129)))
                goto try_rule_6;
        }
        return true;
    try_rule_6:;
    }
    if (yyP130->Kind == kRange) {
        {
            if (!(CheckValofScope(yyP130->Range.Next, yyP129)))
                goto try_rule_7;
        }
        return true;
    try_rule_7:;
    }
    if (yyP130->Kind == kSubscript) {
        {
            if (!(CheckValofScope(yyP130->Subscript.Next, yyP129)))
                goto try_rule_8;
        }
        return true;
    try_rule_8:;
    }
    if (Tree_IsType(yyP130, kIdentifier)) {
        {
            if (!((Symbol(yyP130->Identifier.Sym).Depth >= yyP129)))
                goto try_rule_9;
        }
        return true;
    try_rule_9:;
    }
    return false;
}

bool IsChanOrTimerType(tTree yyP131)
{
    if (Tree_IsType(yyP131, kArray)) {
        {
            if (!((IsChanOrTimerType(yyP131->Array.Type))))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;
    }
    if (yyP131->Kind == kUserChanRecord) {
        return true;
    }
    if (yyP131->Kind == kChan) {
        return true;
    }
    if (yyP131->Kind == kTimer) {
        return true;
    }
    return false;
}

static bool IsDataType(tTree yyP132)
{
    if (Tree_IsType(yyP132, kArray)) {
        {
            if (!((IsDataType(yyP132->Array.Type))))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;
    }
    if (Tree_IsType(yyP132, kPrimitive)) {
        return true;
    }
    if (Tree_IsType(yyP132, kUserDataTypes)) {
        return true;
    }
    return false;
}

bool IsChanType(tTree yyP133)
{
    if (Tree_IsType(yyP133, kArray)) {
        {
            if (!((IsChanType(yyP133->Array.Type))))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;
    }
    if (yyP133->Kind == kUserChanRecord) {
        return true;
    }
    if (yyP133->Kind == kChan) {
        return true;
    }
    return false;
}

bool IsTimerType(tTree yyP134)
{
    if (Tree_IsType(yyP134, kArray)) {
        {
            if (!((IsTimerType(yyP134->Array.Type))))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;
    }
    if (yyP134->Kind == kTimer) {
        return true;
    }
    return false;
}

bool IsArrayType(tTree yyP135)
{
    if (Tree_IsType(yyP135, kArray)) {
        return true;
    }
    return false;
}

bool IsScalarType(tTree yyP136)
{
    if (Tree_IsType(yyP136, kArray)) {
        return false;
    }
    if (Tree_IsType(yyP136, kUserStructTypes)) {
        return false;
    }
    return true;
}

static bool CheckChoicesDiffer(tTree yyP138, tTree yyP137)
{
    if (yyP138->Kind == kNoExpr) {
        return true;
    }
    if (yyP138->Kind == kAnExpr) {
        {
            if (!(CheckExprDiffers(yyP138->AnExpr.Expr, yyP138->AnExpr.Next, yyP137)))
                goto try_rule_2;
            {
                if (!(CheckChoicesDiffer(yyP138->AnExpr.Next, yyP137)))
                    goto try_rule_2;
            }
        }
        return true;
    try_rule_2:;
    }
    return false;
}

static bool CheckExprDiffers(tTree yyP141, tTree yyP140, tTree yyP139)
{
    if (yyP140->Kind == kNoExpr) {
        if (yyP139->Kind == kNoChoice) {
            return true;
        }
        if (yyP139->Kind == kAChoice) {
            {
                if (!(CheckExprDiffers(yyP141, yyP139->AChoice.ExprList, yyP139->AChoice.Next)))
                    goto try_rule_2;
            }
            return true;
        try_rule_2:;
        }
    }
    if (yyP140->Kind == kAnExpr) {
        {
            if (!((!IsConstInt(yyP141))))
                goto try_rule_3;
        }
        return true;
    try_rule_3:;

        {
            if (!((!IsConstInt(yyP140->AnExpr.Expr))))
                goto try_rule_4;
            {
                if (!(CheckExprDiffers(yyP141, yyP140->AnExpr.Next, yyP139)))
                    goto try_rule_4;
            }
        }
        return true;
    try_rule_4:;

        {
            if (!((ValConstInt(yyP141) != ValConstInt(yyP140->AnExpr.Expr))))
                goto try_rule_5;
            {
                if (!(CheckExprDiffers(yyP141, yyP140->AnExpr.Next, yyP139)))
                    goto try_rule_5;
            }
        }
        return true;
    try_rule_5:;
    }
    return false;
}

bool CheckValidDeclType(tTree yyP142)
{
    if (Tree_IsType(yyP142, kArray)) {
        {
            if (!((IsConstInt(yyP142->Array.Expr))))
                goto try_rule_1;
            {
                if (!((ValConstInt(yyP142->Array.Expr) > 0)))
                    goto try_rule_1;
                {
                    if (!(CheckValidDeclType(yyP142->Array.Type)))
                        goto try_rule_1;
                }
            }
        }
        return true;
    try_rule_1:;

        {
            return false;
        }
    }
    return true;
}

bool CheckFuncType(tTree yyP143)
{
    if (yyP143->Kind == kAType) {
        {
            if (!((IS_Mode(xxUserDataTypes))))
                goto try_rule_1;
            {
                if (!((CheckValidDeclType(yyP143->AType.Type))))
                    goto try_rule_1;
                {
                    if (!((IsDataType(yyP143->AType.Type))))
                        goto try_rule_1;
                    {
                        if (!((CheckFuncType(yyP143->AType.Next))))
                            goto try_rule_1;
                    }
                }
            }
        }
        return true;
    try_rule_1:;

        if (Tree_IsType(yyP143->AType.Type, kArray)) {
            {
                if (!((!IS_Mode(xxUserDataTypes))))
                    goto try_rule_2;
                {
                    return false;
                }
            }
        try_rule_2:;
        }
        return true;
    }
    if (yyP143->Kind == kNoType) {
        return true;
    }
    return false;
}

bool CheckEvalBiOp(tTree yyP145, tTree yyP144)
{
    if (Tree_IsType(yyP144, kInteger)) {
        {
            if (!(CheckEvalBiIntOp(yyP145)))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;
    }
    if (Tree_IsType(yyP144, kReal)) {
        {
            if (!(CheckEvalBiRealOp(yyP145)))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;
    }
    if (Tree_IsType(yyP144, kByte)) {
        {
            if (!(CheckEvalBiIntOp(yyP145)))
                goto try_rule_3;
        }
        return true;
    try_rule_3:;
    }
    if (Tree_IsType(yyP145, kLogOp)) {
        if (Tree_IsType(yyP144, kBool)) {
            return true;
        }
    }
    if (Tree_IsType(yyP145, kRelOp)) {
        if (Tree_IsType(yyP144, kBool)) {
            return true;
        }
    }
    if (yyP145->Kind == kAfterOp) {
        if (Tree_IsType(yyP144, kBool)) {
            return true;
        }
    }
    return false;
}

static bool CheckEvalBiIntOp(tTree yyP146)
{
    if (Tree_IsType(yyP146, kMathsOp)) {
        return true;
    }
    if (Tree_IsType(yyP146, kClockOp)) {
        return true;
    }
    if (Tree_IsType(yyP146, kRelOp)) {
        return true;
    }
    if (Tree_IsType(yyP146, kBitOp)) {
        return true;
    }
    if (Tree_IsType(yyP146, kShiftOp)) {
        return true;
    }
    if (yyP146->Kind == kAfterOp) {
        return true;
    }
    return false;
}

static bool CheckEvalBiRealOp(tTree yyP147)
{
    if (Tree_IsType(yyP147, kMathsOp)) {
        return true;
    }
    if (Tree_IsType(yyP147, kRelOp)) {
        return true;
    }
    return false;
}

bool CheckEvalUniOp(tTree yyP150, tTree yyP149, tTree yyP148)
{
    if (Tree_IsType(yyP150, kInteger)) {
        if (yyP149->Kind == kBitNot) {
            {
                if (!((IsConstExpr(yyP148))))
                    goto try_rule_1;
            }
            return true;
        try_rule_1:;
        }
        if (yyP149->Kind == kSubtract) {
            {
                if (!((IsConstExpr(yyP148))))
                    goto try_rule_3;
            }
            return true;
        try_rule_3:;
        }
        if (yyP149->Kind == kMinus) {
            {
                if (!((IsConstExpr(yyP148))))
                    goto try_rule_4;
            }
            return true;
        try_rule_4:;
        }
        if (yyP149->Kind == kPlus) {
            {
                if (!((IsConstExpr(yyP148))))
                    goto try_rule_5;
            }
            return true;
        try_rule_5:;
        }
        if (yyP149->Kind == kAdd) {
            {
                if (!((IsConstExpr(yyP148))))
                    goto try_rule_6;
            }
            return true;
        try_rule_6:;
        }
    }
    if (Tree_IsType(yyP150, kBool)) {
        if (yyP149->Kind == kNot) {
            {
                if (!((IsConstExpr(yyP148))))
                    goto try_rule_2;
            }
            return true;
        try_rule_2:;
        }
    }
    if (Tree_IsType(yyP150, kReal)) {
        if (yyP149->Kind == kSubtract) {
            {
                if (!((IsConstExpr(yyP148))))
                    goto try_rule_7;
            }
            return true;
        try_rule_7:;
        }
        if (yyP149->Kind == kAdd) {
            {
                if (!((IsConstExpr(yyP148))))
                    goto try_rule_8;
            }
            return true;
        try_rule_8:;
        }
    }
    if (Tree_IsType(yyP150, kArray)) {
        if (yyP149->Kind == kSize) {
            {
                if (!((IsConstExpr(yyP150->Array.Expr))))
                    goto try_rule_9;
            }
            return true;
        try_rule_9:;
        }
    }
    return false;
}

tValue EvalBiExpr(tPosition yyP155, tTree yyP154, tValue yyP153, tTree yyP152, tValue yyP151)
{
    tValue Res;
    if (Tree_IsType(yyP154, kInteger)) {
        {
            Res.Number = EvalBiIntOp(yyP155, yyP154, yyP153.Number, yyP152, yyP151.Number);
        }
        return Res;
    }
    if (Tree_IsType(yyP154, kByte)) {
        {
            Res.Number = EvalBiIntOp(yyP155, yyP154, yyP153.Number, yyP152, yyP151.Number);
        }
        return Res;
    }
    if (Tree_IsType(yyP154, kBool)) {
        {
            Res.Number = EvalBiBoolOp(yyP155, yyP154, yyP153.Number, yyP152, yyP151.Number);
        }
        return Res;
    }
    if (Tree_IsType(yyP154, kReal)) {
        if (Tree_IsType(yyP152, kMathsOp)) {
            {
                Res.RNumber.n =
                    EvalBiRealMathsOp(yyP155, yyP154, yyP153.RNumber.n, yyP152, yyP151.RNumber.n);
                Res.RNumber.p = MAX(yyP153.RNumber.p, yyP151.RNumber.p);
            }
            return Res;
        }
        if (Tree_IsType(yyP152, kRelOp)) {
            {
                Res.Number =
                    EvalBiRealRelOp(yyP155, yyP154, yyP153.RNumber.n, yyP152, yyP151.RNumber.n);
            }
            return Res;
        }
    }
    PassFailed("EvalBiExpr");
}

static tInt EvalBiIntOp(tPosition yyP160, tTree yyP159, tInt yyP158, tTree yyP157, tInt yyP156)
{
    tInt res;

    switch (yyP157->Kind) {
    case kAdd:
        return TestIntOVF(yyP160, yyP159, yyP158 + yyP156);

    case kSubtract:
        return TestIntOVF(yyP160, yyP159, yyP158 - yyP156);

    case kMultiply:
        return TestIntOVF(yyP160, yyP159, yyP158 * yyP156);

    case kDivide: {
        if (!((yyP156 != 0)))
            goto try_rule_4;
    }
        return TestIntOVF(yyP160, yyP159, yyP158 / yyP156);
    try_rule_4:;

        return TestIntOVF(yyP160, mUntyped(), 1);

    case kRem: {
        if (!((yyP156 != 0)))
            goto try_rule_6;
    }
        return TestIntOVF(yyP160, yyP159, yyP158 % yyP156);
    try_rule_6:;

        return TestIntOVF(yyP160, mUntyped(), 1);

    case kEqual:
        return yyP158 == yyP156;

    case kNotEqual:
        return yyP158 != yyP156;

    case kLess:
        return yyP158 < yyP156;

    case kGreater:
        return yyP158 > yyP156;

    case kLessEqual:
        return yyP158 <= yyP156;

    case kGreaterEqual:
        return yyP158 >= yyP156;

    case kBitAnd:
        return yyP158 & yyP156;

    case kBitOr:
        return yyP158 | yyP156;

    case kBitEor: {
        res = yyP158 ^ yyP156;
    }
        return res;

    case kShiftOp:
    case kLeftShift:
    case kRightShift: {
        if (!((yyP156 == 0)))
            goto try_rule_17;
    }
        return yyP158;
    try_rule_17:;

        {
            if (!((yyP156 > EvalIntBits(yyP159))))
                goto try_rule_18;
            {
                Message("Shift by invalid value for Integer size. Result is always zero", xxWarning,
                        yyP160);
            }
        }
        return 0;
    try_rule_18:;

        {
            if (!((yyP156 < 0)))
                goto try_rule_19;
            {
                Message("Shift by invalid (negative) value", xxError, yyP160);
            }
        }
        return 0;
    try_rule_19:;

        break;
    }

    if (yyP157->Kind == kLeftShift) {
        {
            res = SignExtendInt(yyP159, yyP158 << yyP156);
        }
        return res;
    }
    if (yyP157->Kind == kRightShift) {
        {
            res = SignExtendInt(yyP159, (tInt)(((tUInt)(EvalIntMask(yyP159) & yyP158)) >> yyP156));
        }
        return res;
    }
    if (yyP157->Kind == kPlus) {
        return SignExtendInt(yyP159, yyP158 + yyP156);
    }
    if (yyP157->Kind == kMinus) {
        return SignExtendInt(yyP159, yyP158 - yyP156);
    }
    if (yyP157->Kind == kTimes) {
        return SignExtendInt(yyP159, yyP158 * yyP156);
    }
    if (yyP157->Kind == kAfterOp) {
        {
            res = ((tUInt)yyP158 > (tUInt)yyP156);
        }
        return res;
    }
    PassFailed("EvalBiIntOp");
}

static int EvalBiBoolOp(tPosition yyP165, tTree yyP164, tInt yyP163, tTree yyP162, tInt yyP161)
{

    switch (yyP162->Kind) {
    case kEqual:
        return yyP163 == yyP161;

    case kNotEqual:
        return yyP163 != yyP161;

    case kLess:
        return yyP163 < yyP161;

    case kGreater:
        return yyP163 > yyP161;

    case kLessEqual:
        return yyP163 <= yyP161;

    case kGreaterEqual:
        return yyP163 >= yyP161;

    case kAnd:
        return yyP163 && yyP161;

    case kOr:
        return yyP163 || yyP161;
    }

    PassFailed("EvalBiBoolOp");
}

static double EvalBiRealMathsOp(tPosition yyP170, tTree yyP169, register double yyP168,
                                tTree yyP167, register double yyP166)
{
    double Res = 0;
    if (yyP167->Kind == kAdd) {
        return yyP168 + yyP166;
    }
    if (yyP167->Kind == kSubtract) {
        return yyP168 - yyP166;
    }
    if (yyP167->Kind == kMultiply) {
        return yyP168 * yyP166;
    }
    if (yyP167->Kind == kDivide) {
        {
            if (!((yyP166 != 0)))
                goto try_rule_4;
        }
        return yyP168 / yyP166;
    try_rule_4:;

        {
            TestIntOVF(yyP170, mUntyped(), 1);
        }
        return Res;
    }
    if (yyP167->Kind == kRem) {
        {
            if (!((yyP166 != 0)))
                goto try_rule_6;
            {
                Res = yyP168 - (yyP166 * (int)(yyP168 / yyP166));
            }
        }
        return Res;
    try_rule_6:;

        {
            TestIntOVF(yyP170, mUntyped(), 1);
        }
        return Res;
    }
    PassFailed("EvalBiRealMathsOp");
}

static int EvalBiRealRelOp(tPosition yyP175, tTree yyP174, register double yyP173, tTree yyP172,
                           register double yyP171)
{
    if (yyP172->Kind == kEqual) {
        return yyP173 == yyP171;
    }
    if (yyP172->Kind == kNotEqual) {
        return yyP173 != yyP171;
    }
    if (yyP172->Kind == kLess) {
        return yyP173 < yyP171;
    }
    if (yyP172->Kind == kGreater) {
        return yyP173 > yyP171;
    }
    if (yyP172->Kind == kLessEqual) {
        return yyP173 <= yyP171;
    }
    if (yyP172->Kind == kGreaterEqual) {
        return yyP173 >= yyP171;
    }
    PassFailed("EvalBiRealRelOp");
}

tValue EvalUniExpr(tTree yyP178, tTree yyP177, tTree yyP176)
{
    tValue Res;
    if (Tree_IsType(yyP178, kInteger)) {
        if (yyP177->Kind == kBitNot) {
            {
                Res.Number = ~ValConstInt(yyP176);
            }
            return Res;
        }
        if (yyP177->Kind == kSubtract) {
            {
                Res.Number = -ValConstInt(yyP176);
            }
            return Res;
        }
        if (yyP177->Kind == kMinus) {
            {
                Res.Number = -ValConstInt(yyP176);
            }
            return Res;
        }
        if (yyP177->Kind == kPlus) {
            {
                Res.Number = ValConstInt(yyP176);
            }
            return Res;
        }
        if (yyP177->Kind == kAdd) {
            {
                Res.Number = ValConstInt(yyP176);
            }
            return Res;
        }
    }
    if (Tree_IsType(yyP178, kBool)) {
        if (yyP177->Kind == kNot) {
            {
                Res.Number = !(ValConstInt(yyP176));
            }
            return Res;
        }
    }
    if (Tree_IsType(yyP178, kReal)) {
        if (yyP177->Kind == kSubtract) {
            {
                Res.RNumber.n = -ValConstExpr(yyP176).RNumber.n;
                Res.RNumber.p = ValConstExpr(yyP176).RNumber.p;
            }
            return Res;
        }
        if (yyP177->Kind == kAdd) {
            {
                Res.RNumber.n = -ValConstExpr(yyP176).RNumber.n;
                Res.RNumber.p = ValConstExpr(yyP176).RNumber.p;
            }
            return Res;
        }
    }
    if (Tree_IsType(yyP178, kArray)) {
        if (yyP177->Kind == kSize) {
            {
                Res.Number = ValConstInt(yyP178->Array.Expr);
            }
            return Res;
        }
    }
    PassFailed("EvalUniExpr");
}

bool CheckConstConvert(tTree yyP179)
{
    if (Tree_IsType(yyP179, kInteger)) {
        return true;
    }
    if (Tree_IsType(yyP179, kBool)) {
        return true;
    }
    if (Tree_IsType(yyP179, kByte)) {
        return true;
    }
    return false;
}

tValue EvalConstConvert(tPosition yyP182, tTree yyP181, tTree yyP180)
{
    tValue Res;
    {
        Res.Number = TestIntOVF(yyP182, yyP181, ValConstInt(yyP180));
    }
    return Res;
}

tValue CheckConst(tPosition yyP186, tTree yyP185, tInt yyP184, bool yyP183)
{
    tValue Res;
    if (Tree_IsType(yyP185, kUntyped)) {
        {
            Res.Number = yyP184;
        }
        return Res;
    }
    {
        if (!((yyP183 == false)))
            goto try_rule_2;
        {
            Res.Number = TestIntOVF(yyP186, yyP185, yyP184);
        }
    }
    return Res;
try_rule_2:;

    {
        Res.Number = SignExtendInt(yyP185, yyP184);
    }
    return Res;
}

bool CheckConstRoundTrunc(tTree yyP188, tTree yyP187)
{
    if (Tree_IsType(yyP188, kReal)) {
        return true;
    }
    if (Tree_IsType(yyP187, kReal)) {
        return true;
    }
    return false;
}

tValue EvalConstTrunc(tPosition yyP192, tTree yyP191, tTree yyP190, tValue yyP189)
{
    tValue Res;
    if (Tree_IsType(yyP191, kReal)) {
        if (Tree_IsType(yyP190, kReal)) {
            {
                Res.RNumber.n = floor(yyP189.RNumber.n);
                Res.RNumber.p = 1.0 + log10(fabs(Res.RNumber.n));
            }
            return Res;
        }
        if (Tree_IsType(yyP190, kInteger)) {
            {
                Res.RNumber.n = (double)yyP189.Number;
                Res.RNumber.p = 1.0 + log10(fabs(Res.RNumber.n));
            }
            return Res;
        }
        if (Tree_IsType(yyP190, kByte)) {
            {
                Res.RNumber.n = (double)yyP189.Number;
                Res.RNumber.p = 1.0 + log10(fabs(Res.RNumber.n));
            }
            return Res;
        }
    }
    if (Tree_IsType(yyP191, kInteger)) {
        if (Tree_IsType(yyP190, kReal)) {
            {
                Res.Number = TestIntOVF(yyP192, yyP191, (tInt)yyP189.RNumber.n);
            }
            return Res;
        }
    }
    if (Tree_IsType(yyP191, kByte)) {
        if (Tree_IsType(yyP190, kReal)) {
            {
                Res.Number = TestIntOVF(yyP192, yyP191, (tInt)yyP189.RNumber.n);
            }
            return Res;
        }
    }
    PassFailed("EvalConstTrunc");
}

tValue EvalConstRound(tPosition yyP196, tTree yyP195, tTree yyP194, tValue yyP193)
{
    tValue Res;
    if (Tree_IsType(yyP195, kReal)) {
        if (Tree_IsType(yyP194, kReal)) {
            {
                Res.RNumber.n = floor(yyP193.RNumber.n + 0.5);
                Res.RNumber.p = 1.0 + log10(fabs(Res.RNumber.n));
                ;
            }
            return Res;
        }
        if (Tree_IsType(yyP194, kInteger)) {
            {
                Res.RNumber.n = (double)yyP193.Number;
                Res.RNumber.p = 1.0 + log10(fabs(Res.RNumber.n));
                ;
            }
            return Res;
        }
        if (Tree_IsType(yyP194, kByte)) {
            {
                Res.RNumber.n = (double)yyP193.Number;
                Res.RNumber.p = 1.0 + log10(fabs(Res.RNumber.n));
                ;
            }
            return Res;
        }
    }
    if (Tree_IsType(yyP195, kInteger)) {
        if (Tree_IsType(yyP194, kReal)) {
            {
                Res.Number = TestIntOVF(yyP196, yyP195, (tInt)(yyP193.RNumber.n + 0.5));
            }
            return Res;
        }
    }
    if (Tree_IsType(yyP195, kByte)) {
        if (Tree_IsType(yyP194, kReal)) {
            {
                Res.Number = TestIntOVF(yyP196, yyP195, (tInt)(yyP193.RNumber.n + 0.5));
            }
            return Res;
        }
    }
    PassFailed("EvalConstRound");
}

bool CheckConstId(tTree yyP197)
{
    if (yyP197 == NULL) {
        {
            return false;
        }
    }
    if (Tree_IsType(yyP197, kAVal)) {
        {
            if (!((IsConstExpr(yyP197->AVal.Expr))))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;
    }
    if (yyP197->Kind == kATagPro) {
        return true;
    }
    if (yyP197->Kind == kAField) {
        return true;
    }
    return false;
}

tValue EvalConstId(tTree yyP198)
{
    tValue Res;
    if (yyP198->Kind == kVal) {
        return ValConstExpr(yyP198->Val.Expr);
    }
    if (Tree_IsType(yyP198, kValRetypes)) {
        {
            if (!((IsArrayType(yyP198->ValRetypes.Type))))
                goto try_rule_2;
        }
        return ValConstExpr(yyP198->ValRetypes.Expr);
    try_rule_2:;

        {
            if (!((IsArrayType(ExprType(yyP198->ValRetypes.Expr)))))
                goto try_rule_3;
            {

                unsigned char tmp[8];
                tConstArray D = (tConstArray)tmp;
                int SS = CalcTypeSize(ArrayPrimType(ExprType(yyP198->ValRetypes.Expr)));
                int DS = CalcTypeSize(yyP198->ValRetypes.Type);

                RetypeConst(SS, GetConstArray(yyP198->ValRetypes.Expr), DS, D);
                Res = ReadConstArray(yyP198->ValRetypes.Type, D);
            }
        }
        return Res;
    try_rule_3:;

        {

            unsigned char tmp1[8], tmp2[8];
            tConstArray D = (tConstArray)tmp1;
            tConstArray S = (tConstArray)tmp2;
            int SS = CalcTypeSize(ArrayPrimType(ExprType(yyP198->ValRetypes.Expr)));
            int DS = CalcTypeSize(yyP198->ValRetypes.Type);

            WriteConstArray(ExprType(yyP198->ValRetypes.Expr),
                            ValConstExpr(yyP198->ValRetypes.Expr), S);
            RetypeConst(SS, S, DS, D);
            Res = ReadConstArray(yyP198->ValRetypes.Type, D);
        }
        return Res;
    }
    if (yyP198->Kind == kATagPro) {
        {
            Res.Number = CountTags(yyP198->ATagPro.Sym);
        }
        return Res;
    }
    if (yyP198->Kind == kAField) {
        {
            Res.Number = CountFields(yyP198->AField.Sym);
        }
        return Res;
    }
    PassFailed("EvalConstId");
}

tInt TestIntOVF(tPosition yyP201, tTree yyP200, tInt yyP199)
{
    if (Tree_IsType(yyP200, kInt64)) {
        return yyP199;
    }
    if (Tree_IsType(yyP200, kInt)) {
        {
            if (!((yyP199 >= MOSTNEGINT && yyP199 <= MOSTPOSINT)))
                goto try_rule_2;
        }
        return yyP199;
    try_rule_2:;
    }
    if (Tree_IsType(yyP200, kInt32)) {
        {
            if (!((yyP199 >= MOSTNEGINT32 && yyP199 <= MOSTPOSINT32)))
                goto try_rule_3;
        }
        return yyP199;
    try_rule_3:;
    }
    if (Tree_IsType(yyP200, kInt16)) {
        {
            if (!((yyP199 >= MOSTNEGINT16 && yyP199 <= MOSTPOSINT16)))
                goto try_rule_4;
        }
        return yyP199;
    try_rule_4:;
    }
    if (Tree_IsType(yyP200, kByte)) {
        {
            if (!((yyP199 & (~BYTEMASK)) == 0))
                goto try_rule_5;
        }
        return yyP199;
    try_rule_5:;
    }
    if (Tree_IsType(yyP200, kBool)) {
        {
            if (!((yyP199 & (~BOOLMASK)) == 0))
                goto try_rule_6;
        }
        return yyP199;
    try_rule_6:;
    }
    {
        yyP199 = 0;
        Message("Overflow when evaluating constant expression", xxError, yyP201);
    }
    return yyP199;
}

tInt SignExtendInt(tTree yyP203, tInt yyP202)
{
    if (Tree_IsType(yyP203, kInt64)) {
        return yyP202;
    }
    if (Tree_IsType(yyP203, kInt)) {
        {
            if (!((IS_Mode(xx16bitINT))))
                goto try_rule_2;
            {
                yyP202 = (tInt)((short)yyP202);
            }
        }
        return yyP202;
    try_rule_2:;

        {
            yyP202 = ((int)yyP202);
        }
        return yyP202;
    }
    if (Tree_IsType(yyP203, kInt32)) {
        {
            yyP202 = ((int)yyP202);
        }
        return yyP202;
    }
    if (Tree_IsType(yyP203, kInt16)) {
        {
            yyP202 = ((short)yyP202);
        }
        return yyP202;
    }
    if (Tree_IsType(yyP203, kByte)) {
        return yyP202;
    }
    if (Tree_IsType(yyP203, kBool)) {
        return yyP202;
    }
    return yyP202;
}

static int CountTags(tSymbol yyP204)
{
    {
        if (!((!Tree_IsType(SymbolKind(yyP204 - 1), kATagPro))))
            goto try_rule_1;
    }
    return 0;
try_rule_1:;

    return 1 + CountTags(yyP204 - 1);
}

static int CountFields(tSymbol yyP205)
{
    {
        if (!((!Tree_IsType(SymbolKind(yyP205 - 1), kAField))))
            goto try_rule_1;
    }
    return 0;
try_rule_1:;

    return 1 + CountFields(yyP205 - 1);
}

static tInt EvalIntBits(tTree yyP206)
{
    if (Tree_IsType(yyP206, kInt)) {
        return 32;
    }
    if (Tree_IsType(yyP206, kByte)) {
        return 8;
    }
    if (Tree_IsType(yyP206, kInt16)) {
        return 16;
    }
    if (Tree_IsType(yyP206, kInt32)) {
        return 32;
    }
    if (Tree_IsType(yyP206, kInt64)) {
        return 64;
    }
    PassFailed("EvalIntBits");
}

tInt EvalMostPos(tTree yyP207)
{
    if (Tree_IsType(yyP207, kByte)) {
        return MOSTPOSBYTE;
    }
    if (Tree_IsType(yyP207, kInt)) {
        return MOSTPOSINT;
    }
    if (Tree_IsType(yyP207, kInt16)) {
        return MOSTPOSINT16;
    }
    if (Tree_IsType(yyP207, kInt32)) {
        return MOSTPOSINT32;
    }
    if (Tree_IsType(yyP207, kInt64)) {
        return MOSTPOSINT64;
    }
    PassFailed("EvalMostPos");
}

tInt EvalMostNeg(tTree yyP208)
{
    if (Tree_IsType(yyP208, kByte)) {
        return MOSTNEGBYTE;
    }
    if (Tree_IsType(yyP208, kInt)) {
        return MOSTNEGINT;
    }
    if (Tree_IsType(yyP208, kInt16)) {
        return MOSTNEGINT16;
    }
    if (Tree_IsType(yyP208, kInt32)) {
        return MOSTNEGINT32;
    }
    if (Tree_IsType(yyP208, kInt64)) {
        return MOSTNEGINT64;
    }
    PassFailed("EvalMostNeg");
}

static tInt EvalIntMask(tTree yyP209)
{
    if (Tree_IsType(yyP209, kByte)) {
        return BYTEMASK;
    }
    if (Tree_IsType(yyP209, kInt)) {
        return INTMASK;
    }
    if (Tree_IsType(yyP209, kInt16)) {
        return INT16MASK;
    }
    if (Tree_IsType(yyP209, kInt32)) {
        return INT32MASK;
    }
    if (Tree_IsType(yyP209, kInt64)) {
        return INT64MASK;
    }
    PassFailed("EvalIntMask");
}

tValue EvalConstSubscript(tTree yyP212, int yyP211, tConstArray yyP210)
{
    tValue Res;
    tTree E;
    if (Tree_IsType(yyP212, kReal32)) {
        {
            Res.RNumber.n = ((float *)yyP210)[yyP211];
            Res.RNumber.p = 0;
        }
        return Res;
    }
    if (Tree_IsType(yyP212, kReal64)) {
        {
            Res.RNumber.n = ((double *)yyP210)[yyP211];
            Res.RNumber.p = 0;
        }
        return Res;
    }
    if (Tree_IsType(yyP212, kPrimitive)) {
        {

            switch (CalcTypeSize(yyP212)) {
            case 1:
                Res.Number = ((unsigned char *)yyP210)[yyP211];
                break;
            case 2:
                Res.Number = ((short *)yyP210)[yyP211];
                break;
            case 4:
                Res.Number = ((int *)yyP210)[yyP211];
                break;
            case 8:
                Res.Number = ((tInt *)yyP210)[yyP211];
                break;
            }
        }
        return Res;
    }
    PassFailed("EvalConstSubscript");
}

tConstArray ConstArrayFromString(tTree yyP214, tStringRef yyP213)
{
    tConstArray CA;
    {
        CA = NewConstArray(LengthSt(yyP213));
        StGetString(yyP213, (char *)CA);
    }
    return CA;
}

tConstArray ConstArrayFromExprList(tTree yyP216, tTree yyP215)
{
    tConstArray CA;
    if (Tree_IsType(yyP216, kArray)) {
        {
            CA = NewConstArray(CalcTypeSize(yyP216));
            FillConstArray(yyP216->Array.Type, yyP215, CA);
        }
        return CA;
    }
    if (Tree_IsType(yyP216, kUserDataTypes)) {
        {
            CA = NewConstArray(CalcTypeSize(yyP216));
            FillConstFields(yyP216, yyP216->UserDataTypes.FieldList, yyP215, CA);
        }
        return CA;
    }
    PassFailed("ConstArrayFromExprList");
}

tConstArray ConstArrayFromDecl(tTree yyP218, tTree yyP217)
{
    tConstArray CA;
    if (yyP217->Kind == kAField) {
        return NoConstArray;
    }
    if (yyP217->Kind == kVal) {
        if (yyP217->Val.Expr->Kind == kElementalExpr) {
            {
                if (!((!IsScalarType(ExprType(yyP217->Val.Expr)))))
                    goto try_rule_2;
            }
            return yyP217->Val.Expr->ElementalExpr.Elemental->Elemental.CA;
        try_rule_2:;
        }
        if (Tree_IsType(yyP217->Val.Expr, kStringElement)) {
            {
                if (!((IsArrayType(ExprType(yyP217->Val.Expr)))))
                    goto try_rule_3;
            }
            return yyP217->Val.Expr->StringElement.CA;
        try_rule_3:;
        }
        if (yyP217->Val.Expr->Kind == kValof) {
            {
                if (!((!IsScalarType(ExprType(yyP217->Val.Expr)))))
                    goto try_rule_4;
            }
            return ConstArrayFromDecl(yyP218, yyP217->Val.Expr);
        try_rule_4:;
        }
    }
    if (yyP217->Kind == kValof) {
        if (yyP217->Valof.ExprList->Kind == kAnExpr) {
            if (yyP217->Valof.ExprList->AnExpr.Expr->Kind == kValof) {
                {
                    if (!((!IsScalarType(ExprType(yyP217->Valof.ExprList->AnExpr.Expr)))))
                        goto try_rule_5;
                }
                return ConstArrayFromDecl(yyP218, yyP217->Valof.ExprList->AnExpr.Expr);
            try_rule_5:;
            }
            if (yyP217->Valof.ExprList->AnExpr.Expr->Kind == kElementalExpr) {
                {
                    if (!((!IsScalarType(ExprType(yyP217->Valof.ExprList->AnExpr.Expr)))))
                        goto try_rule_6;
                }
                return yyP217->Valof.ExprList->AnExpr.Expr->ElementalExpr.Elemental->Elemental.CA;
            try_rule_6:;
            }
            if (Tree_IsType(yyP217->Valof.ExprList->AnExpr.Expr, kStringElement)) {
                {
                    if (!((!IsScalarType(ExprType(yyP217->Valof.ExprList->AnExpr.Expr)))))
                        goto try_rule_7;
                }
                return yyP217->Valof.ExprList->AnExpr.Expr->StringElement.CA;
            try_rule_7:;
            }
        }
    }
    if (Tree_IsType(yyP218, kArray)) {
        if (Tree_IsType(yyP217, kValRetypes)) {
            if (yyP217->ValRetypes.Expr->Kind == kElementalExpr) {
                {
                    if (!((IsArrayType(ExprType(yyP217->ValRetypes.Expr)))))
                        goto try_rule_8;
                    {

                        {
                            tConstArray S, D;
                            int SS = CalcTypeSize(ArrayPrimType(ExprType(yyP217->ValRetypes.Expr)));
                            int DS = CalcTypeSize(ArrayPrimType(yyP218));
                            int sz = CalcTypeSize(yyP218);
                            int psz = CalcTypeSize(ArrayPrimType(yyP218));
                            int count = sz / psz;

                            CA = NewConstArray(sz);
                            S = GetConstArray(yyP217->ValRetypes.Expr);
                            D = CA;

                            while (count-- > 0) {
                                RetypeConst(SS, S, DS, D);
                                D += DS;
                                S += DS;
                            }
                        }
                    }
                }
                return CA;
            try_rule_8:;
            }
            {

                {
                    tConstArray S, D;
                    int SS = CalcTypeSize(ExprType(yyP217->ValRetypes.Expr));
                    int DS = CalcTypeSize(ArrayPrimType(yyP218));

                    CA = NewConstArray(CalcTypeSize(yyP218));
                    S = CA;
                    D = CA;
                    WriteConstArray(ExprType(yyP217->ValRetypes.Expr),
                                    ValConstExpr(yyP217->ValRetypes.Expr), CA);
                    RetypeConst(SS, S, DS, D);
                }
            }
            return CA;
        }
    }
    if (Tree_IsType(yyP217, kSpec)) {
        {
            Message("Implementation restriction: Construct Not Supported", xxError,
                    yyP217->Spec.Pos);
        }
        return NoConstArray;
    }
    {
        fputs("ConstArrayFromDecl-", yyf);
        WriteTreeNode(yyf, yyP217);
    }
    return NoConstArray;
}

static void FillConstArray(tTree yyP221, tTree yyP220, tConstArray yyP219)
{
    if (Tree_IsType(yyP221, kUserDataTypes)) {
        if (yyP220->Kind == kAnExpr) {
            if (yyP220->AnExpr.Expr->Kind == kElementalExpr) {
                {

                    int sz = CalcTypeSize(yyP221);
                    memcpy(yyP219, yyP220->AnExpr.Expr->ElementalExpr.Elemental->Elemental.CA, sz);
                    FillConstArray(yyP221, yyP220->AnExpr.Next, yyP219 + sz);
                }
                return;
            }
        }
    }
    if (Tree_IsType(yyP221, kArray)) {
        if (yyP220->Kind == kAnExpr) {
            if (yyP220->AnExpr.Expr->Kind == kElementalExpr) {
                {

                    int sz = CalcTypeSize(yyP221);
                    memcpy(yyP219, yyP220->AnExpr.Expr->ElementalExpr.Elemental->Elemental.CA, sz);
                    FillConstArray(yyP221, yyP220->AnExpr.Next, yyP219 + sz);
                }
                return;
            }
            if (Tree_IsType(yyP220->AnExpr.Expr, kStringElement)) {
                {

                    int sz = CalcTypeSize(yyP221);
                    memcpy(yyP219, yyP220->AnExpr.Expr->StringElement.CA, sz);
                    FillConstArray(yyP221, yyP220->AnExpr.Next, yyP219 + sz);
                }
                return;
            }
        }
    }
    if (Tree_IsType(yyP221, kPrimitive)) {
        if (yyP220->Kind == kAnExpr) {
            {

                WriteConstArray(yyP221, ValConstExpr(yyP220->AnExpr.Expr), yyP219);
                FillConstArray(yyP221, yyP220->AnExpr.Next, yyP219 + CalcTypeSize(yyP221));
            }
            return;
        }
    };
}

static void FillConstFields(tTree yyP225, tTree yyP224, tTree yyP223, tConstArray yyP222)
{
    if (yyP224->Kind == kAField) {
        if (Tree_IsType(yyP224->AField.Type, kUserDataTypes)) {
            if (yyP223->Kind == kAnExpr) {
                if (yyP223->AnExpr.Expr->Kind == kElementalExpr) {
                    {

                        memcpy(yyP222 + CalcOffset(yyP225, yyP224),
                               yyP223->AnExpr.Expr->ElementalExpr.Elemental->Elemental.CA,
                               CalcTypeSize(yyP224->AField.Type));
                        FillConstFields(yyP225, yyP224->AField.Next, yyP223->AnExpr.Next, yyP222);
                    }
                    return;
                }
            }
        }
        if (Tree_IsType(yyP224->AField.Type, kArray)) {
            if (yyP223->Kind == kAnExpr) {
                if (yyP223->AnExpr.Expr->Kind == kElementalExpr) {
                    {

                        memcpy(yyP222 + CalcOffset(yyP225, yyP224),
                               yyP223->AnExpr.Expr->ElementalExpr.Elemental->Elemental.CA,
                               CalcTypeSize(yyP224->AField.Type));
                        FillConstFields(yyP225, yyP224->AField.Next, yyP223->AnExpr.Next, yyP222);
                    }
                    return;
                }
                if (Tree_IsType(yyP223->AnExpr.Expr, kStringElement)) {
                    {

                        memcpy(yyP222 + CalcOffset(yyP225, yyP224),
                               yyP223->AnExpr.Expr->StringElement.CA,
                               CalcTypeSize(yyP224->AField.Type));
                        FillConstFields(yyP225, yyP224->AField.Next, yyP223->AnExpr.Next, yyP222);
                    }
                    return;
                }
            }
        }
        if (Tree_IsType(yyP224->AField.Type, kPrimitive)) {
            if (yyP223->Kind == kAnExpr) {
                {

                    WriteConstArray(yyP224->AField.Type, ValConstExpr(yyP223->AnExpr.Expr),
                                    yyP222 + CalcOffset(yyP225, yyP224));
                    FillConstFields(yyP225, yyP224->AField.Next, yyP223->AnExpr.Next, yyP222);
                }
                return;
            }
        }
    };
}

tConstArray RangeConstArray(tTree yyP228, tConstArray yyP227, int yyP226)
{
    if (Tree_IsType(yyP228, kArray)) {
        {
            yyP227 = yyP227 + (yyP226 * CalcTypeSize(yyP228->Array.Type));
        }
        return yyP227;
    }
    PassFailed("RangeConstArray");
}

tConstArray SubscriptConstArray(tTree yyP232, tConstArray yyP231, tTree yyP230, tTree yyP229)
{
    if (Tree_IsType(yyP229, kUserDataTypes)) {
        {
            yyP231 = yyP231 + CalcOffset(yyP229, ExprFieldList(yyP230));
        }
        return yyP231;
    }
    {
        yyP231 = yyP231 + (ValConstInt(yyP230) * CalcTypeSize(yyP232));
    }
    return yyP231;
}

static tConstArray GetConstArray(tTree EX)
{
    if (EX->Kind == kElementalExpr) {
        {
            if (!((IsArrayType(ExprType(EX)))))
                goto try_rule_1;
        }
        return EX->ElementalExpr.Elemental->Elemental.CA;
    try_rule_1:;
    }
    if (Tree_IsType(EX, kStringElement)) {
        {
            if (!((IsArrayType(ExprType(EX)))))
                goto try_rule_2;
        }
        return EX->StringElement.CA;
    try_rule_2:;
    }
    {
        Message("Error in ExprConstArray()", xxFatal, EX->Expr.Pos);
    }
    return (tConstArray)NULL;
}

tValue ReadConstArray(tTree yyP234, tConstArray yyP233)
{
    tValue V;

    switch (yyP234->Kind) {
    case kByte:
    case kUserByte: {
        V.Number = *((unsigned char *)yyP233);
    }
        return V;

    case kBool:
    case kUserBool: {
        V.Number = *((unsigned char *)yyP233);
    }
        return V;

    case kInt:
    case kUserInt: {
        if (!((IS_Mode(xx16bitINT))))
            goto try_rule_3;
        {
            short v;
            memcpy(&v, yyP233, 2);
            V.Number = v;
        }
    }
        return V;
    try_rule_3:;

        {
            int v;
            memcpy(&v, yyP233, 4);
            V.Number = v;
        }
        return V;

    case kInt16:
    case kUserInt16: {
        short v;
        memcpy(&v, yyP233, 2);
        V.Number = v;
    }
        return V;

    case kInt32:
    case kUserInt32: {
        int v;
        memcpy(&v, yyP233, 4);
        V.Number = v;
    }
        return V;

    case kReal32:
    case kUserReal32: {
        float v;
        memcpy(&v, yyP233, 4);
        V.RNumber.n = v;
        V.RNumber.p = 7;
    }
        return V;

    case kInt64:
    case kUserInt64: {
        tInt v;
        memcpy(&v, yyP233, 8);
        V.Number = v;
    }
        return V;

    case kReal64:
    case kUserReal64: {
        double v;
        memcpy(&v, yyP233, 8);
        V.RNumber.n = v;
        V.RNumber.p = 14;
    }
        return V;
    }

    PassFailed("ReadConstArray");
}

void WriteConstArray(tTree yyP237, tValue yyP236, tConstArray yyP235)
{

    switch (yyP237->Kind) {
    case kByte:
    case kUserByte: {
        *((char *)yyP235) = yyP236.Number;
    }
        return;

    case kBool:
    case kUserBool: {
        *((char *)yyP235) = yyP236.Number;
    }
        return;

    case kInt:
    case kUserInt: {
        if (!((IS_Mode(xx16bitINT))))
            goto try_rule_3;
        {
            short v = yyP236.Number;
            memcpy(yyP235, &v, 2);
        }
    }
        return;
    try_rule_3:;

        {
            int v = yyP236.Number;
            memcpy(yyP235, &v, 4);
        }
        return;

    case kInt16:
    case kUserInt16: {
        short v = yyP236.Number;
        memcpy(yyP235, &v, 2);
    }
        return;

    case kInt32:
    case kUserInt32: {
        int v = yyP236.Number;
        memcpy(yyP235, &v, 4);
    }
        return;

    case kReal32:
    case kUserReal32: {
        float v = yyP236.RNumber.n;
        memcpy(yyP235, &v, 4);
    }
        return;

    case kInt64:
    case kUserInt64: {
        tInt v = yyP236.Number;
        memcpy(yyP235, &v, 8);
    }
        return;

    case kReal64:
    case kUserReal64: {
        double v = yyP236.RNumber.n;
        memcpy(yyP235, &v, 8);
    }
        return;
    }

    ;
}

static tConstArray NewConstArray(int yyP238)
{
    tConstArray CA;
    {

        if (!(CA = (tConstArray)malloc((yyP238 == 0) ? 1 : yyP238 + 1)))
            Message("Out of heap allocating array", xxError, NoPosition);
    }
    return CA;
}

static void RangeCheckSubscript(tTree yyP240, tTree yyP239)
{
    {
        if (!((IsConstInt(yyP240))))
            goto try_rule_1;
        {
            if (!((IsConstInt(yyP239))))
                goto try_rule_1;
            {
                if (!((ValConstInt(yyP240) >= 0)))
                    goto try_rule_1;
                {
                    if (!((ValConstInt(yyP240) < ValConstInt(yyP239))))
                        goto try_rule_1;
                }
            }
        }
    }
    return;
try_rule_1:;

    {
        if (!((IsConstInt(yyP240))))
            goto try_rule_2;
        {
            if (!((IsConstInt(yyP239))))
                goto try_rule_2;
            {
                Message("Subscript out of range", xxError, yyP240->Expr.Pos);
            }
        }
    }
    return;
try_rule_2:;

    {
        if (!((IsConstInt(yyP240))))
            goto try_rule_3;
        {
            if (!((ValConstInt(yyP240) >= 0)))
                goto try_rule_3;
        }
    }
    return;
try_rule_3:;

    {
        if (!((IsConstInt(yyP240))))
            goto try_rule_4;
        {
            Message("Subscript out of range", xxError, yyP240->Expr.Pos);
        }
    }
    return;
try_rule_4:;

    return;

    ;
}

static void RangeCheckSlice(tTree yyP243, tTree yyP242, tTree yyP241)
{
    {
        if (!((IsConstInt(yyP243))))
            goto try_rule_1;
        {
            if (!((IsConstInt(yyP242))))
                goto try_rule_1;
            {
                if (!((IsConstInt(yyP241))))
                    goto try_rule_1;
                {
                    if (!((ValConstInt(yyP243) >= 0)))
                        goto try_rule_1;
                    {
                        if (!((ValConstInt(yyP242) >= 0)))
                            goto try_rule_1;
                        {
                            if (!(((ValConstInt(yyP243) + ValConstInt(yyP242)) <=
                                   ValConstInt(yyP241))))
                                goto try_rule_1;
                        }
                    }
                }
            }
        }
    }
    return;
try_rule_1:;

    {
        if (!((IsConstInt(yyP243))))
            goto try_rule_2;
        {
            if (!((IsConstInt(yyP242))))
                goto try_rule_2;
            {
                if (!((IsConstInt(yyP241))))
                    goto try_rule_2;
                {
                    Message("Array slice exceeds array bounds", xxError, yyP243->Expr.Pos);
                }
            }
        }
    }
    return;
try_rule_2:;

    {
        RangeCheckSubscript(yyP243, yyP241);
    }
    return;

    ;
}

tTree MakeConstInt(int yyP245, tPosition yyP244)
{
    tTree T;
    tValue TMP;
    {
        TMP.Number = yyP245;
        T = mConst(yyP244, TMP, mInt());
        ExprType(T) = mInt();
        ConstFlag(T->Expr) = true;
        ValConstInt(T) = yyP245;
    }
    return T;
}

static tTree MakeAddExpr(tTree yyP247, tTree yyP246)
{
    tTree T;
    {
        if (!((IsConstInt(yyP247))))
            goto try_rule_1;
        {
            if (!((IsConstInt(yyP246))))
                goto try_rule_1;
            {
                T = mBinary(yyP247->Expr.Pos, yyP247, yyP246, mAdd());
                ExprType(T) = ExprType(yyP247);
                ConstFlag(T->Expr) = true;
                ValConstInt(T) = ValConstInt(yyP247) + ValConstInt(yyP246);
            }
        }
    }
    return T;
try_rule_1:;

    {
        T = mBinary(yyP247->Expr.Pos, yyP247, yyP246, mAdd());
        ExprType(T) = ExprType(yyP247);
        ConstFlag(T->Expr) = false;
    }
    return T;
}

static int CountList(tTree yyP249, tTree yyP248)
{
    if (yyP249->Kind == kAnExpr) {
        {
            if (!(SameType(yyP248, ExprType(yyP249->AnExpr.Expr))))
                goto try_rule_1;
        }
        return CountList(yyP249->AnExpr.Next, yyP248) + 1;
    try_rule_1:;

        {
            Message("Type mismatch in expression list", xxError, yyP249->AnExpr.Expr->Expr.Pos);
        }
        return CountList(yyP249->AnExpr.Next, yyP248) + 1;
    }
    if (yyP249->Kind == kNoExpr) {
        return 1;
    }
    PassFailed("CountList");
}

int CountExprs(tTree yyP250)
{
    if (yyP250->Kind == kAnExpr) {
        return CountExprs(yyP250->AnExpr.Next) + 1;
    }
    if (yyP250->Kind == kNoExpr) {
        return 0;
    }
    PassFailed("CountExprs");
}

static int SizeType(tTree yyP253, tPosition yyP252, bool yyP251, tTree *yyP254)
{
    int V;

    switch (yyP253->Kind) {
    case kArray:
    case kUserArray:
        if (yyP253->Array.Expr->Kind == kUnBound) {
            {
                tTree yyV1;
                if (yyP251 == true) {
                    {
                        V = SizeType(yyP253->Array.Type, yyP252, true, &yyV1);
                        if (yyV1 != NoTree)
                            Message("Too many unspecified dimensions to retype", xxError, yyP252);
                    }
                    *yyP254 = yyP253;
                    {
                        return V;
                    }
                }
            }
        }
        {
            tTree yyV1;
            {
                if (!((!IsConstInt(yyP253->Array.Expr))))
                    goto try_rule_2;
                {
                    if (!(SizeType(yyP253->Array.Type, yyP252, yyP251, &yyV1)))
                        goto try_rule_2;
                }
            }
            *yyP254 = yyV1;
            {
                return -1;
            }
        }
    try_rule_2:;

        {
            tTree yyV1;
            {
                V = SizeType(yyP253->Array.Type, yyP252, yyP251, &yyV1);
            }
            *yyP254 = yyV1;
            {
                return (V < 0) ? V : V * ValConstInt(yyP253->Array.Expr);
            }
        }

    case kInt:
    case kUserInt:
        *yyP254 = NULL;
        return IS_Mode(xx16bitINT) ? 2 : 4;

    case kInt16:
    case kUserInt16:
        *yyP254 = NULL;
        return 2;

    case kInt32:
    case kUserInt32:
        *yyP254 = NULL;
        return 4;

    case kInt64:
    case kUserInt64:
        *yyP254 = NULL;
        return 8;

    case kReal32:
    case kUserReal32:
        *yyP254 = NULL;
        return 4;

    case kReal64:
    case kUserReal64:
        *yyP254 = NULL;
        return 8;

    case kBool:
    case kUserBool:
        *yyP254 = NULL;
        return 1;

    case kByte:
    case kUserByte:
        *yyP254 = NULL;
        return 1;

    case kChan:
        *yyP254 = NULL;
        return sizeof(void *);

    case kUserRecord:
        *yyP254 = NULL;
        return CalcRecordSize(yyP253->UserRecord.FieldList, 0);
    }

    {
        Message("Cannot perform retype involving this base type", xxError, yyP252);
    }
    *yyP254 = NULL;
    return -1;
}

static int AlignToNext(int yyP256, int yyP255)
{
    return ((yyP256 + (yyP255 - 1)) / yyP255) * yyP255;
}

static int CalcRecordSize(tTree yyP258, int yyP257)
{
    int BTS;
    if (yyP258->Kind == kNoField) {
        return AlignToNext(yyP257, USER_ALIGNMENT);
    }
    if (yyP258->Kind == kAField) {
        if (Tree_IsType(yyP258->AField.Type, kPrimitive)) {
            {
                BTS = CalcTypeSize(yyP258->AField.Type);
            }
            return CalcRecordSize(yyP258->AField.Next, AlignToNext(yyP257, BTS) + BTS);
        }
        return CalcRecordSize(yyP258->AField.Next, AlignToNext(yyP257, USER_ALIGNMENT) +
                                                       CalcTypeSize(yyP258->AField.Type));
    }
    PassFailed("CalcRecordSize");
}

static int CalcPackedRecordSize(tTree yyP260, int yyP259)
{
    int BTS;
    if (yyP260->Kind == kNoField) {
        return yyP259;
    }
    if (yyP260->Kind == kAField) {
        return CalcPackedRecordSize(yyP260->AField.Next,
                                    yyP259 + CalcTypeSize(yyP260->AField.Type));
    }
    PassFailed("CalcPackedRecordSize");
}

static int CalcRecordOffset(tTree yyP263, tTree yyP262, int yyP261)
{
    int BTS;
    if (yyP263->Kind == kAField) {
        if (Tree_IsType(yyP263->AField.Type, kPrimitive)) {
            if (yyP262->Kind == kAField) {
                {
                    if (!((yyP263->AField.Sym == yyP262->AField.Sym)))
                        goto try_rule_1;
                }
                return AlignToNext(yyP261, CalcTypeSize(yyP263->AField.Type));
            try_rule_1:;
            }
            {
                BTS = CalcTypeSize(yyP263->AField.Type);
            }
            return CalcRecordOffset(yyP263->AField.Next, yyP262, AlignToNext(yyP261, BTS) + BTS);
        }
        if (yyP262->Kind == kAField) {
            {
                if (!((yyP263->AField.Sym == yyP262->AField.Sym)))
                    goto try_rule_2;
            }
            return AlignToNext(yyP261, USER_ALIGNMENT);
        try_rule_2:;
        }
        return CalcRecordOffset(yyP263->AField.Next, yyP262,
                                AlignToNext(yyP261, USER_ALIGNMENT) +
                                    CalcTypeSize(yyP263->AField.Type));
    }
    PassFailed("CalcRecordOffset");
}

static int CalcPackedRecordOffset(tTree yyP266, tTree yyP265, int yyP264)
{
    int BTS;
    if (yyP266->Kind == kAField) {
        if (yyP265->Kind == kAField) {
            {
                if (!((yyP266->AField.Sym == yyP265->AField.Sym)))
                    goto try_rule_1;
            }
            return yyP264;
        try_rule_1:;
        }
        return CalcPackedRecordOffset(yyP266->AField.Next, yyP265,
                                      yyP264 + CalcTypeSize(yyP266->AField.Type));
    }
    PassFailed("CalcPackedRecordOffset");
}

int CalcOffset(tTree yyP268, tTree yyP267)
{
    if (yyP268->Kind == kUserRecord) {
        return CalcRecordOffset(yyP268->UserRecord.FieldList, yyP267, 0);
    }
    if (yyP268->Kind == kUserPackedRecord) {
        return CalcPackedRecordOffset(yyP268->UserPackedRecord.FieldList, yyP267, 0);
    }
    PassFailed("CalcOffset");
}

int CalcTypeSize(tTree yyP269)
{

    switch (yyP269->Kind) {
    case kArray:
    case kUserArray: {
        if (!((IsConstExpr(yyP269->Array.Expr))))
            goto try_rule_1;
    }
        return ValConstInt(yyP269->Array.Expr) * CalcTypeSize(yyP269->Array.Type);
    try_rule_1:;

        break;
    case kUserRecord:
        return CalcRecordSize(yyP269->UserRecord.FieldList, 0);

    case kUserPackedRecord:
        return CalcPackedRecordSize(yyP269->UserPackedRecord.FieldList, 0);

    case kInt:
    case kUserInt:
        return IS_Mode(xx16bitINT) ? 2 : 4;

    case kInt16:
    case kUserInt16:
        return 2;

    case kInt32:
    case kUserInt32:
        return 4;

    case kInt64:
    case kUserInt64:
        return 8;

    case kReal32:
    case kUserReal32:
        return 4;

    case kReal64:
    case kUserReal64:
        return 8;

    case kBool:
    case kUserBool:
        return 1;

    case kByte:
    case kUserByte:
        return 1;
    }

    {
        Message("Internal Error - ConstArray Evaluation", xxError, NoPosition);
    }
    return -1;
}

tTree ReduceElement(tTree yyP271, tTree yyP270)
{
    if (Tree_IsType(yyP271, kIdentifier)) {
        return yyP271;
    }
    if (yyP271->Kind == kRange) {
        if (yyP270 == NULL) {
            {
                yyP271->Range.Next = ReduceElement(yyP271->Range.Next, yyP271);
            }
            return yyP271;
        }
        if (yyP270->Kind == kRange) {
            {
                yyP270->Range.From = MakeAddExpr(yyP270->Range.From, yyP271->Range.From);
            }
            return ReduceElement(yyP271->Range.Next, yyP270);
        }
        if (yyP270->Kind == kSubscript) {
            {
                yyP270->Subscript.Expr = MakeAddExpr(yyP270->Subscript.Expr, yyP271->Range.From);
            }
            return ReduceElement(yyP271->Range.Next, yyP270);
        }
    }
    if (yyP271->Kind == kSubscript) {
        {
            yyP271->Subscript.Next = ReduceElement(yyP271->Subscript.Next, yyP271);
        }
        return yyP271;
    }
    PassFailed("ReduceElement");
}

tTree ReduceElemental(tTree yyP272)
{
    if (Tree_IsType(yyP272, kElement)) {
        return ReduceElement(yyP272, NoTree);
    }
    if (Tree_IsType(yyP272, kTableElement)) {
        return yyP272;
    }
    PassFailed("ReduceElemental");
}

static tTree SplatSymbolTableFormals(tPosition yyP277, tTree yyP276, tSymbol yyP275, int yyP274,
                                     tTree yyP273)
{
    if (yyP276->Kind == kAnExpr) {
        {
            if (!((yyP274 == SymbolDepth(yyP275))))
                goto try_rule_1;
            {
                if (!((Tree_IsType(SymbolKind(yyP275), kAFormal))))
                    goto try_rule_1;
                {
                    if (!((Tree_IsType(SymbolKind(yyP275)->AFormal.By, kByVal))))
                        goto try_rule_1;
                    {
                        SymbolKind(yyP275) =
                            mVal(yyP276->AnExpr.Expr->Expr.Pos, CopyTree(SymbolType(yyP275)),
                                 yyP275, yyP276->AnExpr.Expr);
                    }
                }
            }
        }
        return SplatSymbolTableFormals(yyP277, yyP276->AnExpr.Next, yyP275 + 1, yyP274,
                                       mASpec(SymbolKind(yyP275), yyP273));
    try_rule_1:;

        if (yyP276->AnExpr.Expr->Kind == kElementalExpr) {
            {
                if (!((yyP274 == SymbolDepth(yyP275))))
                    goto try_rule_2;
                {
                    if (!((Tree_IsType(SymbolKind(yyP275), kAFormal))))
                        goto try_rule_2;
                    {
                        if (!((Tree_IsType(SymbolKind(yyP275)->AFormal.By, kByRef))))
                            goto try_rule_2;
                        {
                            SymbolKind(yyP275) =
                                mIs(yyP276->AnExpr.Expr->ElementalExpr.Elemental->Elemental.Pos,
                                    CopyTree(SymbolType(yyP275)), yyP275,
                                    yyP276->AnExpr.Expr->ElementalExpr.Elemental);
                        }
                    }
                }
            }
            return SplatSymbolTableFormals(yyP277, yyP276->AnExpr.Next, yyP275 + 1, yyP274,
                                           mASpec(SymbolKind(yyP275), yyP273));
        try_rule_2:;
        }
        {
            if (!((yyP274 == SymbolDepth(yyP275))))
                goto try_rule_3;
            {
                if (!((Tree_IsType(SymbolKind(yyP275), kAFormal))))
                    goto try_rule_3;
                {
                    Message("Expected pass by reference argument", xxError, yyP277);
                }
            }
        }
        return yyP273;
    try_rule_3:;

        {
            Message("Too many arguments to inline function", xxError, yyP277);
        }
        return yyP273;
    }
    if (yyP276->Kind == kNoExpr) {
        {
            if (!((yyP274 == SymbolDepth(yyP275))))
                goto try_rule_5;
            {
                if (!((Tree_IsType(SymbolKind(yyP275), kAFormal))))
                    goto try_rule_5;
                {
                    Message("Too few arguments to inline function", xxError, yyP277);
                }
            }
        }
        return yyP273;
    try_rule_5:;

        return yyP273;
    }
    PassFailed("SplatSymbolTableFormals");
}

static tTree AppendSpecList(tTree yyP279, tTree yyP278)
{
    if (yyP279->Kind == kASpec) {
        {
            yyP279->ASpec.Next = AppendSpecList(yyP279->ASpec.Next, yyP278);
        }
        return yyP279;
    }
    if (yyP279->Kind == kNoSpec) {
        return yyP278;
    }
    PassFailed("AppendSpecList");
}

static void UpdateFuncSymbol(tTree yyP280)
{

    switch (yyP280->Kind) {
    case kParRep: {
        if (!((yyP280->ParRep.Sym >= FirstFormal)))
            goto try_rule_1;
        {
            if (!((yyP280->ParRep.Sym < FunctionInlining)))
                goto try_rule_1;
            {
                yyP280->ParRep.Sym = yyP280->ParRep.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->ParRep.Sym) = yyP280;
            }
        }
    }
        return;
    try_rule_1:;

        break;
    case kAProcess: {
        if (!((yyP280->AProcess.Sym >= FirstFormal)))
            goto try_rule_2;
        {
            if (!((yyP280->AProcess.Sym < FunctionInlining)))
                goto try_rule_2;
            {
                yyP280->AProcess.Sym = yyP280->AProcess.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->AProcess.Sym) = yyP280;
            }
        }
    }
        return;
    try_rule_2:;

        break;
    case kValof: {
        if (!((yyP280->Valof.Sym >= FirstFormal)))
            goto try_rule_3;
        {
            if (!((yyP280->Valof.Sym < FunctionInlining)))
                goto try_rule_3;
            {
                yyP280->Valof.Sym = yyP280->Valof.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->Valof.Sym) = yyP280;
            }
        }
    }
        return;
    try_rule_3:;

        break;
    case kTable:
    case kUserLiteral: {
        if (!((yyP280->Table.Sym >= FirstFormal)))
            goto try_rule_4;
        {
            if (!((yyP280->Table.Sym < FunctionInlining)))
                goto try_rule_4;
            {
                yyP280->Table.Sym = yyP280->Table.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->Table.Sym) = yyP280;
            }
        }
    }
        return;
    try_rule_4:;

        break;
    case kString: {
        if (!((yyP280->String.Sym >= FirstFormal)))
            goto try_rule_5;
        {
            if (!((yyP280->String.Sym < FunctionInlining)))
                goto try_rule_5;
            {
                yyP280->String.Sym = yyP280->String.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->String.Sym) = yyP280;
            }
        }
    }
        return;
    try_rule_5:;

        break;
    case kCCode: {
        if (!((yyP280->CCode.Scope >= FirstFormal)))
            goto try_rule_6;
        {
            if (!((yyP280->CCode.Scope < FunctionInlining)))
                goto try_rule_6;
            {
                yyP280->CCode.Scope = yyP280->CCode.Scope + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_6:;

        break;
    case kHCode: {
        if (!((yyP280->HCode.Scope >= FirstFormal)))
            goto try_rule_7;
        {
            if (!((yyP280->HCode.Scope < FunctionInlining)))
                goto try_rule_7;
            {
                yyP280->HCode.Scope = yyP280->HCode.Scope + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_7:;

        break;
    case kIdentifier:
    case kUnmappedIdentifier: {
        if (!((yyP280->Identifier.Scope >= FirstFormal)))
            goto try_rule_8;
        {
            if (!((yyP280->Identifier.Scope < FunctionInlining)))
                goto try_rule_8;
            {
                yyP280->Identifier.Scope = yyP280->Identifier.Scope + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_8:;

        break;
    case kIs: {
        if (!((yyP280->Is.Sym >= FirstFormal)))
            goto try_rule_9;
        {
            if (!((yyP280->Is.Sym < FunctionInlining)))
                goto try_rule_9;
            {
                yyP280->Is.Sym = yyP280->Is.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->Is.Sym) = yyP280;
                SymbolType(yyP280->Is.Sym) = yyP280->Is.Type;
            }
        }
    }
        return;
    try_rule_9:;

        break;
    case kAVal:
    case kVal:
    case kValRetypes:
    case kValReshapes: {
        if (!((yyP280->AVal.Sym >= FirstFormal)))
            goto try_rule_10;
        {
            if (!((yyP280->AVal.Sym < FunctionInlining)))
                goto try_rule_10;
            {
                yyP280->AVal.Sym = yyP280->AVal.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->AVal.Sym) = yyP280;
                SymbolType(yyP280->AVal.Sym) = yyP280->AVal.Type;
            }
        }
    }
        return;
    try_rule_10:;

        break;
    case kRetypes:
    case kReshapes: {
        if (!((yyP280->Retypes.Sym >= FirstFormal)))
            goto try_rule_11;
        {
            if (!((yyP280->Retypes.Sym < FunctionInlining)))
                goto try_rule_11;
            {
                yyP280->Retypes.Sym = yyP280->Retypes.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->Retypes.Sym) = yyP280;
                SymbolType(yyP280->Retypes.Sym) = yyP280->Retypes.Type;
            }
        }
    }
        return;
    try_rule_11:;

        break;
    case kDefSeqPro: {
        if (!((yyP280->DefSeqPro.Sym >= FirstFormal)))
            goto try_rule_12;
        {
            if (!((yyP280->DefSeqPro.Sym < FunctionInlining)))
                goto try_rule_12;
            {
                yyP280->DefSeqPro.Sym = yyP280->DefSeqPro.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->DefSeqPro.Sym) = yyP280;
            }
        }
    }
        return;
    try_rule_12:;

        break;
    case kDefTagPro: {
        if (!((yyP280->DefTagPro.Sym >= FirstFormal)))
            goto try_rule_13;
        {
            if (!((yyP280->DefTagPro.Sym < FunctionInlining)))
                goto try_rule_13;
            {
                yyP280->DefTagPro.Sym = yyP280->DefTagPro.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->DefTagPro.Sym) = yyP280;
            }
        }
    }
        return;
    try_rule_13:;

        break;
    case kDefAProc:
    case kDefProc:
    case kInlineDefProc:
    case kPrototypeProc: {
        if (!((yyP280->DefAProc.Sym >= FirstFormal)))
            goto try_rule_14;
        {
            if (!((yyP280->DefAProc.Sym < FunctionInlining)))
                goto try_rule_14;
            {
                yyP280->DefAProc.Sym = yyP280->DefAProc.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->DefAProc.Sym) = yyP280;
            }
        }
    }
        return;
    try_rule_14:;

        break;
    case kDefAFunc:
    case kDefFunc:
    case kInlineDefFunc:
    case kDefIsFunc:
    case kInlineDefIsFunc:
    case kPrototypeFunc: {
        if (!((yyP280->DefAFunc.Sym >= FirstFormal)))
            goto try_rule_15;
        {
            if (!((yyP280->DefAFunc.Sym < FunctionInlining)))
                goto try_rule_15;
            {
                yyP280->DefAFunc.Sym = yyP280->DefAFunc.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->DefAFunc.Sym) = yyP280;
                SymbolType(yyP280->DefAFunc.Sym) = yyP280->DefAFunc.TypeList;
            }
        }
    }
        return;
    try_rule_15:;

        break;
    case kAFormal: {
        if (!((yyP280->AFormal.Sym >= FirstFormal)))
            goto try_rule_16;
        {
            if (!((yyP280->AFormal.Sym < FunctionInlining)))
                goto try_rule_16;
            {
                yyP280->AFormal.Sym = yyP280->AFormal.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->AFormal.Sym) = yyP280;
            }
        }
    }
        return;
    try_rule_16:;

        break;
    case kReplicator: {
        if (!((yyP280->Replicator.Sym >= FirstFormal)))
            goto try_rule_17;
        {
            if (!((yyP280->Replicator.Sym < FunctionInlining)))
                goto try_rule_17;
            {
                yyP280->Replicator.Sym = yyP280->Replicator.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->Replicator.Sym) = yyP280;
                SymbolType(yyP280->Replicator.Sym) = mInt();
            }
        }
    }
        return;
    try_rule_17:;

        break;
    case kATagPro: {
        if (!((yyP280->ATagPro.Sym >= FirstFormal)))
            goto try_rule_18;
        {
            if (!((yyP280->ATagPro.Sym < FunctionInlining)))
                goto try_rule_18;
            {
                yyP280->ATagPro.Sym = yyP280->ATagPro.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->ATagPro.Sym) = yyP280;
            }
        }
    }
        return;
    try_rule_18:;

        break;
    case kAnId: {
        if (!((yyP280->AnId.Sym >= FirstFormal)))
            goto try_rule_19;
        {
            if (!((yyP280->AnId.Sym < FunctionInlining)))
                goto try_rule_19;
            {
                yyP280->AnId.Sym = yyP280->AnId.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_19:;

        break;
    case kUserArray: {
        if (!((yyP280->UserArray.Sym >= FirstFormal)))
            goto try_rule_20;
        {
            if (!((yyP280->UserArray.Sym < FunctionInlining)))
                goto try_rule_20;
            {
                yyP280->UserArray.Sym = yyP280->UserArray.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_20:;

        break;
    case kUserInt: {
        if (!((yyP280->UserInt.Sym >= FirstFormal)))
            goto try_rule_21;
        {
            if (!((yyP280->UserInt.Sym < FunctionInlining)))
                goto try_rule_21;
            {
                yyP280->UserInt.Sym = yyP280->UserInt.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_21:;

        break;
    case kUserInt16: {
        if (!((yyP280->UserInt16.Sym >= FirstFormal)))
            goto try_rule_22;
        {
            if (!((yyP280->UserInt16.Sym < FunctionInlining)))
                goto try_rule_22;
            {
                yyP280->UserInt16.Sym = yyP280->UserInt16.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_22:;

        break;
    case kUserInt32: {
        if (!((yyP280->UserInt32.Sym >= FirstFormal)))
            goto try_rule_23;
        {
            if (!((yyP280->UserInt32.Sym < FunctionInlining)))
                goto try_rule_23;
            {
                yyP280->UserInt32.Sym = yyP280->UserInt32.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_23:;

        break;
    case kUserInt64: {
        if (!((yyP280->UserInt64.Sym >= FirstFormal)))
            goto try_rule_24;
        {
            if (!((yyP280->UserInt64.Sym < FunctionInlining)))
                goto try_rule_24;
            {
                yyP280->UserInt64.Sym = yyP280->UserInt64.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_24:;

        break;
    case kUserReal32: {
        if (!((yyP280->UserReal32.Sym >= FirstFormal)))
            goto try_rule_25;
        {
            if (!((yyP280->UserReal32.Sym < FunctionInlining)))
                goto try_rule_25;
            {
                yyP280->UserReal32.Sym = yyP280->UserReal32.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_25:;

        break;
    case kUserReal64: {
        if (!((yyP280->UserReal64.Sym >= FirstFormal)))
            goto try_rule_26;
        {
            if (!((yyP280->UserReal64.Sym < FunctionInlining)))
                goto try_rule_26;
            {
                yyP280->UserReal64.Sym = yyP280->UserReal64.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_26:;

        break;
    case kUserByte: {
        if (!((yyP280->UserByte.Sym >= FirstFormal)))
            goto try_rule_27;
        {
            if (!((yyP280->UserByte.Sym < FunctionInlining)))
                goto try_rule_27;
            {
                yyP280->UserByte.Sym = yyP280->UserByte.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_27:;

        break;
    case kUserBool: {
        if (!((yyP280->UserBool.Sym >= FirstFormal)))
            goto try_rule_28;
        {
            if (!((yyP280->UserBool.Sym < FunctionInlining)))
                goto try_rule_28;
            {
                yyP280->UserBool.Sym = yyP280->UserBool.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_28:;

        break;
    case kUserStructTypes:
    case kUserDataTypes:
    case kUserRecord:
    case kUserPackedRecord:
    case kUserUnion:
    case kUserChanRecord: {
        if (!((yyP280->UserStructTypes.Sym >= FirstFormal)))
            goto try_rule_29;
        {
            if (!((yyP280->UserStructTypes.Sym < FunctionInlining)))
                goto try_rule_29;
            {
                yyP280->UserStructTypes.Sym =
                    yyP280->UserStructTypes.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_29:;

        break;
    case kAField: {
        if (!((yyP280->AField.Sym >= FirstFormal)))
            goto try_rule_30;
        {
            if (!((yyP280->AField.Sym < FunctionInlining)))
                goto try_rule_30;
            {
                yyP280->AField.Sym = yyP280->AField.Sym + (FirstActual - FirstFormal);
                SymbolKind(yyP280->AField.Sym) = yyP280;
                SymbolType(yyP280->AField.Sym) = yyP280->AField.Type;
            }
        }
    }
        return;
    try_rule_30:;

        break;
    case kNamed: {
        if (!((yyP280->Named.Sym >= FirstFormal)))
            goto try_rule_31;
        {
            if (!((yyP280->Named.Sym < FunctionInlining)))
                goto try_rule_31;
            {
                yyP280->Named.Sym = yyP280->Named.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_31:;

        break;
    case kFuncCall: {
        if (!((yyP280->FuncCall.Sym >= FirstFormal)))
            goto try_rule_32;
        {
            if (!((yyP280->FuncCall.Sym < FunctionInlining)))
                goto try_rule_32;
            {
                yyP280->FuncCall.Sym = yyP280->FuncCall.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_32:;

        break;
    case kInstance: {
        if (!((yyP280->Instance.Sym >= FirstFormal)))
            goto try_rule_33;
        {
            if (!((yyP280->Instance.Sym < FunctionInlining)))
                goto try_rule_33;
            {
                yyP280->Instance.Scope = yyP280->Instance.Scope + (FirstActual - FirstFormal);
                yyP280->Instance.Sym = yyP280->Instance.Sym + (FirstActual - FirstFormal);
            }
        }
    }
        return;
    try_rule_33:;

        break;
    }

    return;

    ;
}

static tTree CopyFuncBody(tTree yyP284, tTree yyP283, int yyP282, tSymbol yyP281)
{
    tTree NODE;
    if (yyP284->Kind == kInlineDefFunc) {
        {
            NODE = CopyTree(yyP284->InlineDefFunc.Valof);
            NODE->Valof.SpecList = AppendSpecList(yyP283, NODE->Valof.SpecList);
            NODE->Valof.VS = yyP282;
            NODE->Valof.Sym = yyP281;
        }
        return NODE;
    }
    if (Tree_IsType(yyP284, kDefIsFunc)) {
        {
            tTree yyV1;
            {
                yyV1 = MakeTree(kSkip);
                yyV1->Skip.Pos = yyP284->DefIsFunc.Pos;
                {
                    tTree yyW1;
                    yyW1 = MakeTree(kNoSpec);
                    yyV1->Skip.SpecList = yyW1;
                }
                NODE = mValof(yyP284->DefIsFunc.Pos, yyP283, yyV1,
                              CopyTree(yyP284->DefIsFunc.ExprList), yyP281, yyP282);
            }
            {
                return NODE;
            }
        }
    }
    PassFailed("CopyFuncBody");
}

static bool WithinScope(tSymbol yyP286, tSymbol yyP285)
{
    {
        if (!((yyP286 > yyP285)))
            goto try_rule_1;
        {
            if (!((SymbolScope(yyP286) == yyP285)))
                goto try_rule_1;
        }
    }
    return true;
try_rule_1:;

    {
        if (!((yyP286 > yyP285)))
            goto try_rule_2;
        {
            if (!(WithinScope(SymbolScope(yyP286), yyP285)))
                goto try_rule_2;
        }
    }
    return true;
try_rule_2:;

    return false;
}

tTree CreateFuncCall(tPosition yyP290, tSymbol yyP289, tTree yyP288, tInt yyP287)
{
    tTree NODE;
    tSymbol NS;
    {
        if (!((IsSTVFunction(SymbolKind(yyP289)))))
            goto try_rule_1;
        {
            NS = AddSymbol(NoIdent);
            NODE = mElementalExpr(
                yyP290, mTableExpr(yyP290, mFuncCall(yyP290, yyP289, yyP288, yyP287), NS));
            SymbolKind(NS) = NODE;
        }
    }
    return NODE;
try_rule_1:;

    {
        if (!((Tree_IsType(SymbolKind(yyP289), kInlineDefFunc) ||
               Tree_IsType(SymbolKind(yyP289), kDefIsFunc))))
            goto try_rule_2;
        {
            OpenAtScope(SymbolScope(yyP289));
            {
                int depth = SymbolDepth(yyP289) + 1;
                int i;
                tTree formals = SymbolKind(yyP289)->InlineDefFunc.Formals;
                if (Tree_IsType(formals, kNoFormals))
                    FirstFormal = formals->NoFormals.Sym;
                else if (Tree_IsType(formals, kNoFormal))
                    Message("Internal failure- couldn't find start of formal list", xxFatal,
                            yyP290);
                else
                    FirstFormal = formals->AFormal.Sym;
                FunctionInlining = yyP289;
                FirstActual = FunctionInlining;
                i = FirstFormal;
                while (i < yyP289) {
                    while (depth < SymbolDepth(i)) {
                        OpenScope();
                        depth++;
                    }
                    while (depth > SymbolDepth(i)) {
                        CloseScope();
                        depth--;
                    }
                    {
                        tSymbol tmp = AddSymbol(Symbol(i).Id);
                        if (FirstActual == FunctionInlining)
                            FirstActual = tmp;
                        SymbolType(tmp) = SymbolType(i);
                        SymbolKind(tmp) = SymbolKind(i);
                    }
                    i++;
                }
                while (depth > SymbolDepth(i)) {
                    CloseScope();
                    depth--;
                };
                NODE = CopyFuncBody(SymbolKind(yyP289),
                                    SplatSymbolTableFormals(yyP290, yyP288, FirstActual,
                                                            SymbolDepth(FirstActual), mNoSpec()),
                                    yyP287, AddSymbol(NoIdent));
                NODE->Valof.FuncCall = mFuncCall(yyP290, yyP289, yyP288, yyP287);
                SymbolKind(NODE->Valof.Sym) = NODE;
                TraverseTreeTD(NODE, UpdateFuncSymbol);
            }
        }
    }
    return NODE;
try_rule_2:;

    return mFuncCall(yyP290, yyP289, yyP288, yyP287);
}

tTree CreateProcCall(tPosition yyP295, tTree yyP294, tSymbol yyP293, tTree yyP292, tSymbol yyP291)
{
    tTree NODE;
    {
        if (!((Tree_IsType(SymbolKind(yyP293), kInlineDefProc))))
            goto try_rule_1;
        {
            OpenAtScope(SymbolScope(yyP293));
            {
                int depth = SymbolDepth(yyP293) + 1;
                int i;
                tTree formals = SymbolKind(yyP293)->InlineDefProc.Formals;
                if (Tree_IsType(formals, kNoFormals))
                    FirstFormal = formals->NoFormals.Sym;
                else if (Tree_IsType(formals, kNoFormal))
                    Message("Internal failure- couldn't find start of formal list", xxFatal,
                            yyP295);
                else
                    FirstFormal = formals->AFormal.Sym;

                FunctionInlining = yyP293;
                FirstActual = FunctionInlining;
                i = FirstFormal;
                while (i < yyP293) {
                    while (depth < SymbolDepth(i)) {
                        OpenScope();
                        depth++;
                    }
                    while (depth > SymbolDepth(i)) {
                        CloseScope();
                        depth--;
                    }
                    {
                        tSymbol tmp = AddSymbol(Symbol(i).Id);
                        if (FirstActual == FunctionInlining)
                            FirstActual = tmp;
                        SymbolType(tmp) = SymbolType(i);
                        SymbolKind(tmp) = SymbolKind(i);
                    }
                    i++;
                }
                while (depth > SymbolDepth(i)) {
                    CloseScope();
                    depth--;
                };
                NODE = CopyTree(SymbolKind(yyP293)->InlineDefProc.Process);
                NODE->Process.SpecList =
                    AppendSpecList(SplatSymbolTableFormals(yyP295, yyP292, FirstActual,
                                                           SymbolDepth(FirstActual), mNoSpec()),
                                   NODE->Process.SpecList);
                TraverseTreeTD(NODE, UpdateFuncSymbol);
            }
        }
    }
    return NODE;
try_rule_1:;

    return mInstance(yyP295, yyP294, yyP293, yyP292, yyP291);
}

bool CheckValidUserType(tTree yyP296)
{
    if (Tree_IsType(yyP296, kUserDataTypes)) {
        {
            if (!((!CheckAllDataFields(yyP296->UserDataTypes.FieldList))))
                goto try_rule_1;
            {
                return false;
            }
        }
    try_rule_1:;
    }
    if (yyP296->Kind == kUserChanRecord) {
        {
            if (!((!CheckAllChanFields(yyP296->UserChanRecord.FieldList))))
                goto try_rule_2;
            {
                return false;
            }
        }
    try_rule_2:;
    }
    return true;
}

static bool CheckAllDataFields(tTree yyP297)
{
    if (yyP297->Kind == kNoField) {
        return true;
    }
    if (yyP297->Kind == kAField) {
        {
            if (!(IsDataType(yyP297->AField.Type)))
                goto try_rule_2;
            {
                if (!(CheckAllDataFields(yyP297->AField.Next)))
                    goto try_rule_2;
            }
        }
        return true;
    try_rule_2:;
    }
    return false;
}

static bool CheckAllChanFields(tTree yyP298)
{
    if (yyP298->Kind == kNoField) {
        return true;
    }
    if (yyP298->Kind == kAField) {
        {
            if (!(IsChanType(yyP298->AField.Type)))
                goto try_rule_2;
            {
                if (!(CheckAllChanFields(yyP298->AField.Next)))
                    goto try_rule_2;
            }
        }
        return true;
    try_rule_2:;
    }
    return false;
}

tTree GetTagProtocol(tTree yyP299)
{
    if (yyP299 == NULL) {
        return NULL;
    }
    if (yyP299->Kind == kChan) {
        if (yyP299->Chan.Protocol->Kind == kNamed) {
            {
                if (!((Tree_IsType(SymbolKind(yyP299->Chan.Protocol->Named.Sym), kDefTagPro))))
                    goto try_rule_2;
            }
            return SymbolKind(yyP299->Chan.Protocol->Named.Sym)->DefTagPro.TagProList;
        try_rule_2:;
        }
    }
    return NULL;
}

void LookupProtocolTag(tIdent yyP302, tPosition yyP301, tTree yyP300, tSymbol *yyP303)
{
    if (yyP300->Kind == kNoTagPro) {
        *yyP303 = NoSymbol;
        return;
    }
    if (yyP300->Kind == kATagPro) {
        {
            if (!((yyP302 == Symbol(yyP300->ATagPro.Sym).Id)))
                goto try_rule_2;
        }
        *yyP303 = yyP300->ATagPro.Sym;
        return;
    try_rule_2:;

        {
            tSymbol yyV1;
            {
                LookupProtocolTag(yyP302, yyP301, yyP300->ATagPro.Next, &yyV1);
            }
            *yyP303 = yyV1;
            return;
        }
    };
}

tTree LookupField(tIdent yyP306, tPosition yyP305, tTree yyP304, tSymbol *yyP307)
{
    tTree FL;
    if (yyP304->Kind == kNoField) {
        *yyP307 = NoSymbol;
        return yyP304;
    }
    if (yyP304->Kind == kAField) {
        {
            if (!((yyP306 == Symbol(yyP304->AField.Sym).Id)))
                goto try_rule_2;
        }
        *yyP307 = yyP304->AField.Sym;
        return yyP304;
    try_rule_2:;

        {
            tSymbol yyV1;
            {
                FL = LookupField(yyP306, yyP305, yyP304->AField.Next, &yyV1);
            }
            *yyP307 = yyV1;
            {
                return FL;
            }
        }
    }
    PassFailed("LookupField");
}

tTree GetFieldList(tTree yyP308)
{
    if (yyP308 == NULL) {
        return NoTree;
    }
    if (Tree_IsType(yyP308, kUserStructTypes)) {
        return yyP308->UserStructTypes.FieldList;
    }
    return NoTree;
}

tTree ArrayPrimType(tTree yyP309)
{
    if (Tree_IsType(yyP309, kArray)) {
        return ArrayPrimType(yyP309->Array.Type);
    }
    if (Tree_IsType(yyP309, kPrimitive)) {
        return yyP309;
    }
    PassFailed("ArrayPrimType");
}

void MarkNonAtomicIf(tTree IF)
{
    if (IF->Kind == kIf) {
        {
            IF->If.ATOMIC = false;
            MarkNonAtomicIfList(IF->If.ChoiceList);
        }
        return;
    }
    if (IF->Kind == kIfRep) {
        {
            IF->IfRep.ATOMIC = false;
            MarkNonAtomicIfList(IF->IfRep.ChoiceList);
        }
        return;
    };
}

static void MarkNonAtomicIfList(tTree IF)
{
    if (IF->Kind == kAChoice) {
        {
            IF->AChoice.ATOMIC = false;
            MarkNonAtomicIfList(IF->AChoice.Next);
        }
        return;
    }
    if (IF->Kind == kANewIf) {
        {
            IF->ANewIf.ATOMIC = false;
            MarkNonAtomicIf(IF->ANewIf.IfType);
            MarkNonAtomicIfList(IF->ANewIf.Next);
        }
        return;
    }
    if (IF->Kind == kNoChoice) {
        return;
    };
}
