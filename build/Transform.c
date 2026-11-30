/* Lower typed Occam constructs for the C emitter. */

#include "Transform.h"
#include <stdio.h>
#include <string.h>
#include "Tree.h"

#include <stdlib.h>
#include "TypeChk.h"

#define writetIdent(a)                                                                             \
    {                                                                                              \
        if (a != NoIdent && a != 0)                                                                \
            WriteIdent(yyf, a);                                                                    \
        else                                                                                       \
            fputs("NoIdent", yyf);                                                                 \
    }
#define writetSymbol(a)                                                                            \
    {                                                                                              \
        if (Symbol(a).CId != NoIdent && Symbol(a).CId != 0)                                        \
            WriteIdent(yyf, Symbol(a).CId);                                                        \
        else                                                                                       \
            fputs("NoSymbol", yyf);                                                                \
    }
#define NewLine()                                                                                  \
    {                                                                                              \
        fputc('\n', yyf);                                                                          \
    }

/*{{{  static tIdent EnsureUniqueId(tSymbol,char *prefix)*/
static tIdent EnsureUniqueId(tSymbol S, char *prefix, bool check)
{
    int i;
    tIdent PId = PrefixId(MakeIdent(prefix, strlen(prefix)), Symbol(S).CId, '_');

    if (check) {
        for (i = Symbol(S).Scope; i > 0; i = Symbol(i).Scope) {
            if (Symbol(i).CId == PId) {
                int len = LengthSt(GetStringRef(PId));
                char *str;

                if (!(str = (char *)malloc(len + 12)))
                    Message("Out of Heap", xxFatal, NoPosition);
                GetString(PId, str);
                sprintf(&str[len], "_%d", i);
                /*
            printf("Name Clash on symbol %d - ",S);
            printf("renaming to %s\n",str);
          */
                Symbol(i).CId = MakeIdent(str, strlen(str));
                free(str);
                break;
            }
        }
    }

    return PId;
}

/*}}}*/

static _Noreturn void PassFailed(const char *routine)
{
    (void)fprintf(stderr, "Error: module Transform, routine %s failed\n", routine);
    exit(EXIT_FAILURE);
}

static void TransOuterSpecList(tTree specs);
static void TransOuterSpec(tTree yyP3);
static void TransProc(tTree yyP4);
static void TransProcList(tTree yyP5);
static void TransParProcList(tTree yyP7, tPosition yyP6);
static tTree TransParProc(tTree yyP11, tPosition yyP10, tTree yyP9, tSymbol yyP8);
static void TransPlacedList(tTree yyP13, tPosition yyP12);
static void TransPlaced(tTree yyP17, tPosition yyP16, tTree yyP15, tSymbol yyP14);
static tTree TransCall(tSymbol yyP19, tPosition yyP18);
static tTree TransExprList(tTree yyP21, bool yyP20);
static tTree TransParamList(tTree yyP23, tTree yyP22);
static tTree TransParamExpr(tTree *E, bool yyP24);
static tTree TransExpr(tTree *E, bool yyP26, bool yyP25);
static tTree TransCaseList(tTree yyP27);
static tTree TransElemental(tTree yyP28);
static tTree TransElement(tTree yyP29);
static tTree TransTableElement(tTree yyP31, bool yyP30, tTree *yyP32);
static tTree TransStringElement(tTree yyP33, tTree *yyP34);
static tTree RecurseTableElement(tTree yyP35);
static tTree RecurseStringElement(tTree yyP36);
static tTree TransRepl(tTree yyP37);
static void TransAltList(tTree yyP38);
static tTree TransGuard(tTree yyP39);
static void TransChoiceList(tTree yyP40);
static tTree TransSpecList(tTree yyP41);
static tTree TransSpec(tTree yyP42);
static tTree TransDefIs2Func(tTree yyP43);
static tTree Par2Instance(tTree yyP47, tPosition yyP46, tTree yyP45, tSymbol yyP44);
static tTree CatSpecList(tTree yyP49, tTree yyP48);
static tTree AppendSpec(tTree yyP51, tTree yyP50);
static tTree ForceTypeList(tTree yyP52);
static int CountTypeList(tTree yyP53);
static tTree SimplifyTableElement(tTree E);
static tTree SimplifyStringElement(tTree E);
static tTree EvalExprListSubscript(tTree yyP55, int yyP54);
static tTree EvalExprListConstantSlice(tTree yyP58, int yyP57, int yyP56);
static tTree EvalExprListVariableSlice(tTree yyP60, int yyP59);
static tTree EvalStringSubscript(tTree yyP62, int yyP61);
static tTree EvalStringConstantSlice(tTree yyP65, int yyP64, int yyP63);
static tTree EvalStringVariableSlice(tTree yyP67, int yyP66);
static tTree ReduceOneDimArraySize(tTree yyP69, int yyP68);
static tTree EnsureTableElement(tTree yyP70);
static tTree EnsureStringElement(tTree yyP71);
static void AddCGNext(tTree T);
static void SetCGNext(tTree T, tTree N);

void Transform(tTree root)
{
    if (root->Kind != kStart || root->Start.Process->Kind != kNullProcess)
        return;

    AddCGNext(root);
    TransOuterSpecList(root->Start.Process->NullProcess.SpecList);
}

static void TransOuterSpecList(tTree specs)
{
    for (; specs->Kind == kASpec; specs = specs->ASpec.Next) {
        specs->ASpec.Spec = TransDefIs2Func(specs->ASpec.Spec);
        TransOuterSpec(specs->ASpec.Spec);
    }
}

static void TransOuterSpec(tTree yyP3)
{

    switch (yyP3->Kind) {
    case kDefProc:
    case kInlineDefProc: {
        ResetUniqueIds();
        yyP3->DefProc.isPar = false;
        TreeRoot->Start.OuterProc = yyP3->DefProc.Sym;
        TransProc(yyP3->DefProc.Process);
        AddCGNext(yyP3);
        Symbol(yyP3->DefProc.Sym).CId = EnsureUniqueId(yyP3->DefProc.Sym, "P", true);
    }
        return;

    case kPrototypeProc: {
        if (!((yyP3->PrototypeProc.Lang == xxOccam || yyP3->PrototypeProc.Lang == xxAtomicOccam)))
            goto try_rule_2;
        {
            AddCGNext(yyP3);
            Symbol(yyP3->PrototypeProc.Sym).CId =
                EnsureUniqueId(yyP3->PrototypeProc.Sym, "P", false);
        }
    }
        return;
    try_rule_2:;

        {
            AddCGNext(yyP3);
            Symbol(yyP3->PrototypeProc.Sym).CId = Symbol(yyP3->PrototypeProc.Sym).Id;
        }
        return;

    case kDefFunc:
    case kInlineDefFunc: {
        ResetUniqueIds();
        TreeRoot->Start.OuterProc = yyP3->DefFunc.Sym;
        yyP3->DefFunc.Valof->Valof.SpecList = TransSpecList(yyP3->DefFunc.Valof->Valof.SpecList);
        TransProc(yyP3->DefFunc.Valof->Valof.Process);
        yyP3->DefFunc.Valof->Valof.SpecList =
            CatSpecList(yyP3->DefFunc.Valof->Valof.SpecList,
                        TransExprList(yyP3->DefFunc.Valof->Valof.ExprList, false));
        AddCGNext(yyP3);
        Symbol(yyP3->DefFunc.Sym).CId = EnsureUniqueId(yyP3->DefFunc.Sym, "F", true);
    }
        return;

    case kPrototypeFunc: {
        if (!((yyP3->PrototypeFunc.Lang == xxOccam || yyP3->PrototypeFunc.Lang == xxAtomicOccam)))
            goto try_rule_5;
        {
            AddCGNext(yyP3);
            Symbol(yyP3->PrototypeFunc.Sym).CId =
                EnsureUniqueId(yyP3->PrototypeFunc.Sym, "F", false);
        }
    }
        return;
    try_rule_5:;

        {
            AddCGNext(yyP3);
            Symbol(yyP3->PrototypeFunc.Sym).CId = Symbol(yyP3->PrototypeFunc.Sym).Id;
        }
        return;

    case kHCode: {
        AddCGNext(yyP3);
    }
        return;

    case kNullSpec:
        return;

    case kAVal:
    case kVal:
    case kValRetypes:
    case kValReshapes: {
        Symbol(yyP3->AVal.Sym).CId = EnsureUniqueId(yyP3->AVal.Sym, "S", true);
    }
        return;

    case kDefSeqPro:
        return;

    case kDefTagPro:
        return;

    case kDeclType:
        return;
    }

    {
        fputs("Fallen through TransOuterSpec with kind ", yyf);
        printf("%d", yyP3->Kind);
        fputs("\n", yyf);
    }
    return;

    ;
}

static void TransProc(tTree yyP4)
{

    switch (yyP4->Kind) {
    case kAssign: {
        yyP4->Assign.SpecList = TransSpecList(yyP4->Assign.SpecList);
        yyP4->Assign.SpecList =
            CatSpecList(yyP4->Assign.SpecList, TransExprList(yyP4->Assign.Lval, false));
        yyP4->Assign.SpecList =
            CatSpecList(yyP4->Assign.SpecList, TransExprList(yyP4->Assign.Rval, false));
    }
        return;

    case kAlt: {
        yyP4->Alt.SpecList = TransSpecList(yyP4->Alt.SpecList);
        TransAltList(yyP4->Alt.AltList);
    }
        return;

    case kAltRep: {
        yyP4->AltRep.SpecList = TransSpecList(yyP4->AltRep.SpecList);
        yyP4->AltRep.SpecList =
            CatSpecList(yyP4->AltRep.SpecList, TransRepl(yyP4->AltRep.Replicator));
        TransAltList(yyP4->AltRep.AltList);
    }
        return;

    case kInput: {
        yyP4->Input.SpecList = TransSpecList(yyP4->Input.SpecList);
        yyP4->Input.SpecList = CatSpecList(yyP4->Input.SpecList, TransElement(yyP4->Input.Element));
        yyP4->Input.SpecList =
            CatSpecList(yyP4->Input.SpecList, TransExprList(yyP4->Input.ExprList, false));
    }
        return;

    case kOutput: {
        yyP4->Output.SpecList = TransSpecList(yyP4->Output.SpecList);
        yyP4->Output.SpecList =
            CatSpecList(yyP4->Output.SpecList, TransElement(yyP4->Output.Element));
        yyP4->Output.SpecList =
            CatSpecList(yyP4->Output.SpecList, TransExprList(yyP4->Output.ExprList, false));
    }
        return;

    case kCaseIn: {
        yyP4->CaseIn.SpecList = TransSpecList(yyP4->CaseIn.SpecList);
        yyP4->CaseIn.SpecList =
            CatSpecList(yyP4->CaseIn.SpecList, TransElement(yyP4->CaseIn.Element));
        yyP4->CaseIn.SpecList =
            CatSpecList(yyP4->CaseIn.SpecList, TransCaseList(yyP4->CaseIn.CaseList));
    }
        return;

    case kAfter: {
        yyP4->After.SpecList = TransSpecList(yyP4->After.SpecList);
        yyP4->After.SpecList = CatSpecList(yyP4->After.SpecList, TransElement(yyP4->After.Element));
        yyP4->After.SpecList =
            CatSpecList(yyP4->After.SpecList, TransExpr(&yyP4->After.Expr, false, false));
    }
        return;

    case kSeq: {
        yyP4->Seq.SpecList = TransSpecList(yyP4->Seq.SpecList);
        TransProcList(yyP4->Seq.ProcList);
    }
        return;

    case kSeqRep: {
        yyP4->SeqRep.SpecList = TransSpecList(yyP4->SeqRep.SpecList);
        yyP4->SeqRep.SpecList =
            CatSpecList(yyP4->SeqRep.SpecList, TransRepl(yyP4->SeqRep.Replicator));
        TransProc(yyP4->SeqRep.Process);
    }
        return;

    case kPar: {
        if (!((yyP4->Par.PType == xxPlacedPar)))
            goto try_rule_10;
        {
            yyP4->Par.SpecList = TransSpecList(yyP4->Par.SpecList);
            TransPlacedList(yyP4->Par.ProcList, yyP4->Par.Pos);
        }
    }
        return;
    try_rule_10:;

        {
            yyP4->Par.SpecList = TransSpecList(yyP4->Par.SpecList);
            TransParProcList(yyP4->Par.ProcList, yyP4->Par.Pos);
        }
        return;

    case kParRep: {
        if (!((yyP4->ParRep.PType == xxPlacedPar)))
            goto try_rule_11;
        {
            yyP4->ParRep.SpecList = TransSpecList(yyP4->ParRep.SpecList);
            TransPlaced(yyP4->ParRep.Process, yyP4->ParRep.Pos, yyP4->ParRep.Replicator,
                        yyP4->ParRep.Sym);
            yyP4->ParRep.SpecList =
                CatSpecList(yyP4->ParRep.SpecList, TransRepl(yyP4->ParRep.Replicator));
        }
    }
        return;
    try_rule_11:;

        {
            yyP4->ParRep.SpecList = TransSpecList(yyP4->ParRep.SpecList);
            yyP4->ParRep.Process = TransParProc(yyP4->ParRep.Process, yyP4->ParRep.Pos,
                                                yyP4->ParRep.Replicator, yyP4->ParRep.Sym);
            yyP4->ParRep.SpecList =
                CatSpecList(yyP4->ParRep.SpecList, TransRepl(yyP4->ParRep.Replicator));
        }
        return;

    case kIf: {
        yyP4->If.SpecList = TransSpecList(yyP4->If.SpecList);
        TransChoiceList(yyP4->If.ChoiceList);
    }
        return;

    case kIfRep: {
        yyP4->IfRep.SpecList = TransSpecList(yyP4->IfRep.SpecList);
        yyP4->IfRep.SpecList = CatSpecList(yyP4->IfRep.SpecList, TransRepl(yyP4->IfRep.Replicator));
        TransChoiceList(yyP4->IfRep.ChoiceList);
    }
        return;

    case kCase: {
        yyP4->Case.SpecList = TransSpecList(yyP4->Case.SpecList);
        yyP4->Case.SpecList =
            CatSpecList(yyP4->Case.SpecList, TransExpr(&yyP4->Case.Selector, false, false));
        TransChoiceList(yyP4->Case.ChoiceList);
    }
        return;

    case kWhile: {
        yyP4->While.SpecList = TransSpecList(yyP4->While.SpecList);
        yyP4->While.SpecList =
            CatSpecList(yyP4->While.SpecList, TransExpr(&yyP4->While.Expr, false, false));
        TransProc(yyP4->While.Process);
    }
        return;

    case kSkip: {
        yyP4->Skip.SpecList = TransSpecList(yyP4->Skip.SpecList);
    }
        return;

    case kStop: {
        yyP4->Stop.SpecList = TransSpecList(yyP4->Stop.SpecList);
    }
        return;

    case kCCode: {
        yyP4->CCode.SpecList = TransSpecList(yyP4->CCode.SpecList);
    }
        return;

    case kInstance: {
        yyP4->Instance.SpecList = TransSpecList(yyP4->Instance.SpecList);
        yyP4->Instance.SpecList =
            CatSpecList(yyP4->Instance.SpecList,
                        TransParamList(yyP4->Instance.ExprList,
                                       SymbolKind(yyP4->Instance.Sym)->DefAProc.Formals));
        yyP4->Instance.Frame = TransCall(yyP4->Instance.Sym, yyP4->Instance.Pos);
        yyP4->Instance.SpecList = AppendSpec(yyP4->Instance.SpecList, yyP4->Instance.Frame);
    }
        return;

    case kNullProcess: {
        yyP4->NullProcess.SpecList = TransSpecList(yyP4->NullProcess.SpecList);
    }
        return;
    }

    ;
}

static void TransProcList(tTree yyP5)
{
    if (yyP5->Kind == kAProcess) {
        {
            TransProc(yyP5->AProcess.Process);
            TransProcList(yyP5->AProcess.Next);
        }
        return;
    }
    if (yyP5->Kind == kNoProcess) {
        return;
    };
}

static void TransParProcList(tTree yyP7, tPosition yyP6)
{
    if (yyP7->Kind == kAProcess) {
        {
            yyP7->AProcess.Process =
                TransParProc(yyP7->AProcess.Process, yyP6, NoTree, yyP7->AProcess.Sym);
            TransParProcList(yyP7->AProcess.Next, yyP6);
        }
        return;
    }
    if (yyP7->Kind == kNoProcess) {
        return;
    };
}

static tTree TransParProc(tTree yyP11, tPosition yyP10, tTree yyP9, tSymbol yyP8)
{
    tTree NewP, SL;
    tFrame Frame;
    if (yyP11->Kind == kProcessor) {
        {
            NewP = TransParProc(yyP11->Processor.Process, yyP10, yyP9, yyP8);
        }
        return NewP;
    }
    {
        if (!((yyP9 == NoTree)))
            goto try_rule_2;
        {
            NewP = Par2Instance(yyP11, yyP10, yyP9, yyP8);
            NewP->Instance.Scope = yyP8;
            SL = NewP->Instance.SpecList;
            SL = CatSpecList(SL, TransExprList(NewP->Instance.ExprList, false));
            Frame = mParFrame(yyP10, UniqueId('T'), UniqueId('C'), yyP8, -1);
            SL = AppendSpec(SL, Frame);
            NewP->Instance.SpecList = SL;
            NewP->Instance.Frame = Frame;
        }
    }
    return NewP;
try_rule_2:;

    {
        if (!((ValConstInt(yyP9->Replicator.For) <= 0)))
            goto try_rule_3;
        {
            NewP = mSkip(yyP10, mNoSpec());
        }
    }
    return NewP;
try_rule_3:;

    {
        NewP = Par2Instance(yyP11, yyP10, yyP9, yyP8);
        NewP->Instance.Scope = yyP8;
        SL = NewP->Instance.SpecList;
        SL = CatSpecList(SL, TransExprList(NewP->Instance.ExprList, false));
        Frame =
            mParFrame(yyP10, UniqueId('T'), UniqueId('C'), yyP8, ValConstInt(yyP9->Replicator.For));
        SL = AppendSpec(SL, Frame);
        NewP->Instance.SpecList = SL;
        NewP->Instance.Frame = Frame;
    }
    return NewP;
}

static void TransPlacedList(tTree yyP13, tPosition yyP12)
{
    if (yyP13->Kind == kAProcess) {
        {
            TransPlaced(yyP13->AProcess.Process, yyP12, NoTree, yyP13->AProcess.Sym);
            TransPlacedList(yyP13->AProcess.Next, yyP12);
        }
        return;
    }
    if (yyP13->Kind == kNoProcess) {
        return;
    };
}

static void TransPlaced(tTree yyP17, tPosition yyP16, tTree yyP15, tSymbol yyP14)
{
    if (yyP17->Kind == kProcessor) {
        {
            yyP17->Processor.Process = TransParProc(yyP17->Processor.Process, yyP16, yyP15, yyP14);
        }
        return;
    }
    if (yyP17->Kind == kPar) {
        {
            TransPlacedList(yyP17->Par.ProcList, yyP16);
        }
        return;
    }
    if (yyP17->Kind == kParRep) {
        {
            TransPlaced(yyP17->ParRep.Process, yyP16, yyP17->ParRep.Replicator, yyP17->ParRep.Sym);
        }
        return;
    };
}

static tTree TransCall(tSymbol yyP19, tPosition yyP18)
{
    {
        {
            tTree yyV1;
            yyV1 = MakeTree(kCallFrame);
            yyV1->CallFrame.Pos = yyP18;
            yyV1->CallFrame.Id = UniqueId('C');
            yyV1->CallFrame.Sym = yyP19;
            return yyV1;
        }
    }
}

static tTree TransExprList(tTree yyP21, bool yyP20)
{
    if (yyP21->Kind == kAnExpr) {
        return CatSpecList(TransExpr(&yyP21->AnExpr.Expr, false, yyP20),
                           TransExprList(yyP21->AnExpr.Next, yyP20));
    }
    if (yyP21->Kind == kNoExpr) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kNoSpec);
                return yyV1;
            }
        }
    }
    PassFailed("TransExprList");
}

static tTree TransParamList(tTree yyP23, tTree yyP22)
{
    if (yyP23->Kind == kAnExpr) {
        if (yyP22->Kind == kAFormal) {
            if (yyP22->AFormal.By->Kind == kByRef) {
                return CatSpecList(TransParamExpr(&yyP23->AnExpr.Expr, false),
                                   TransParamList(yyP23->AnExpr.Next, yyP22->AFormal.Next));
            }
            if (yyP22->AFormal.By->Kind == kByVal) {
                return CatSpecList(TransParamExpr(&yyP23->AnExpr.Expr, true),
                                   TransParamList(yyP23->AnExpr.Next, yyP22->AFormal.Next));
            }
        }
    }
    if (yyP23->Kind == kNoExpr) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kNoSpec);
                return yyV1;
            }
        }
    }
    PassFailed("TransParamList");
}

static tTree TransParamExpr(tTree *E, bool yyP24)
{
    tTree SL;
    if ((*E)->Kind == kElementalExpr) {
        if (Tree_IsType((*E)->ElementalExpr.Elemental, kTableElement)) {
            {
                tTree yyV1;
                if (yyP24 == false) {
                    {
                        SL = TransTableElement((*E)->ElementalExpr.Elemental, true, &yyV1);
                        (*E)->ElementalExpr.Elemental = yyV1;
                    }
                    {
                        return SL;
                    }
                }
            }
        }
    }
    return TransExpr(&(*E), false, false);
}

static tTree TransExpr(tTree *E, bool yyP26, bool yyP25)
{
    tTree SL;
    tTree TMP1;
    if ((*E)->Kind == kElementalExpr) {
        if (Tree_IsType((*E)->ElementalExpr.Elemental, kTableElement)) {
            {
                TMP1 = SimplifyTableElement((*E)->ElementalExpr.Elemental);
                if (!(((*E)->ElementalExpr.Elemental != TMP1)))
                    goto try_rule_1;
                {

                    if (Tree_IsType(TMP1, kTableElement))
                        (*E)->ElementalExpr.Elemental = TMP1;
                    else
                        (*E) = TMP1;

                    SL = TransExpr(&(*E), yyP26, yyP25);
                }
            }
            return SL;
        try_rule_1:;
        }
    }
    if (Tree_IsType((*E), kStringElement)) {
        {
            TMP1 = SimplifyStringElement((*E));
            if (!(((*E) != TMP1)))
                goto try_rule_2;
            {
                (*E) = TMP1;
                SL = TransExpr(&(*E), yyP26, yyP25);
                if (!((false)))
                    goto try_rule_2;
            }
        }
        return SL;
    try_rule_2:;
    }
    if ((*E)->Kind == kBinary) {
        {
            SL = CatSpecList(TransExpr(&(*E)->Binary.Lop, false, false),
                             TransExpr(&(*E)->Binary.Rop, false, false));
        }
        return SL;
    }
    if ((*E)->Kind == kUnary) {
        {
            SL = TransExpr(&(*E)->Unary.Expr, false, false);
        }
        return SL;
    }
    if ((*E)->Kind == kValof) {
        {
            if (!((!(*E)->Valof.C)))
                goto try_rule_5;
            {
                if (!(((*E)->Valof.FuncCall != NoTree)))
                    goto try_rule_5;
                {
                    (*E) = (*E)->Valof.FuncCall;
                    SL = TransExpr(&(*E), yyP26, yyP25);
                }
            }
        }
        return SL;
    try_rule_5:;
    }

    switch ((*E)->Kind) {
    case kValof: {
        tTree yyV1;
        tTree yyV2;
        {
            if (!((!(*E)->Valof.C || !IsScalarType((*E)->Valof.SynType))))
                goto try_rule_6;
            {
                yyV1 = MakeTree(kNoFormal);
                TMP1 = mInlineDefFunc((*E)->Valof.Pos, (*E)->Valof.Sym,
                                      ForceTypeList((*E)->Valof.SynType), yyV1, (*E));
                SymbolKind(TMP1->DefFunc.Sym) = TMP1;
                SymbolType(TMP1->DefFunc.Sym) = (*E)->Valof.SynType;
                yyV2 = MakeTree(kASpec);
                yyV2->ASpec.Spec = TMP1;
                yyV2->ASpec.Next = TransSpec(TMP1);
                SL = yyV2;
                TMP1->DefFunc.PUOut = (*E)->Valof.PUOut;
                (*E) = mFuncCall((*E)->Valof.Pos, (*E)->Valof.Sym, mNoExpr(), (*E)->Valof.VS);
                (*E)->FuncCall.SynType = TMP1->DefFunc.TypeList;
                SL = CatSpecList(SL, TransExpr(&(*E), yyP26, yyP25));
            }
        }
        {
            return SL;
        }
    }
    try_rule_6:;

        break;
    case kFuncCall:
        return TransParamList((*E)->FuncCall.ExprList,
                              SymbolKind((*E)->FuncCall.Sym)->DefAFunc.Formals);

    case kConvert:
        return TransExpr(&(*E)->Convert.Expr, false, false);

    case kRound:
        return TransExpr(&(*E)->Round.Expr, false, false);

    case kTrunc:
        return TransExpr(&(*E)->Trunc.Expr, false, false);

    case kCountArray:
        return CatSpecList(TransExpr(&(*E)->CountArray.Length, false, false),
                           TransExpr(&(*E)->CountArray.Expr, false, false));

    case kElementalExpr:
        if (Tree_IsType((*E)->ElementalExpr.Elemental, kElement)) {
            return TransElement((*E)->ElementalExpr.Elemental);
        }
        if (Tree_IsType((*E)->ElementalExpr.Elemental, kTable)) {
            {
                tTree yyV1;
                if (yyP26 == false) {
                    if (yyP25 == false) {
                        {
                            SL = TransTableElement((*E)->ElementalExpr.Elemental, false, &yyV1);
                            (*E)->ElementalExpr.Elemental = yyV1;
                        }
                        {
                            return SL;
                        }
                    }
                }
            }
            {
                SL = RecurseTableElement((*E)->ElementalExpr.Elemental);
            }
            return SL;
        }
        if (Tree_IsType((*E)->ElementalExpr.Elemental, kTableElement)) {
            {
                tTree yyV1;
                {
                    SL = TransTableElement((*E)->ElementalExpr.Elemental, false, &yyV1);
                    (*E)->ElementalExpr.Elemental = yyV1;
                }
                {
                    return SL;
                }
            }
        }
        break;
    case kStringElement:
    case kString:
    case kStringSubscript:
    case kStringRange: {
        tTree yyV1;
        tTree yyV2;
        if (yyP26 == false) {
            {
                SL = TransStringElement((*E), &yyV1);
                yyV2 = MakeTree(kElementalExpr);
                yyV2->ElementalExpr.Pos = (*E)->StringElement.Pos;
                yyV2->ElementalExpr.Elemental = yyV1;
                (*E) = yyV2;
                ConstFlag((*E)->Expr) = false;
                ExprType((*E)) = ElementType(yyV1);
            }
            {
                return SL;
            }
        }
    }
        {
            SL = RecurseStringElement((*E));
        }
        return SL;
    }

    {
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }
}

static tTree TransCaseList(tTree yyP27)
{
    if (yyP27->Kind == kACase) {
        {
            yyP27->ACase.SpecList = TransSpecList(yyP27->ACase.SpecList);
            yyP27->ACase.SpecList =
                CatSpecList(yyP27->ACase.SpecList, TransExprList(yyP27->ACase.ExprList, false));
            TransProc(yyP27->ACase.Process);
        }
        return TransCaseList(yyP27->ACase.Next);
    }
    if (yyP27->Kind == kNoCase) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kNoSpec);
                return yyV1;
            }
        }
    }
    PassFailed("TransCaseList");
}

static tTree TransElemental(tTree yyP28)
{
    if (Tree_IsType(yyP28, kElement)) {
        return TransElement(yyP28);
    }
    if (Tree_IsType(yyP28, kTableElement)) {
        return RecurseTableElement(yyP28);
    }
    PassFailed("TransElemental");
}

static tTree TransElement(tTree yyP29)
{
    tTree SL;
    if (Tree_IsType(yyP29, kIdentifier)) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kNoSpec);
                return yyV1;
            }
        }
    }
    if (yyP29->Kind == kSubscript) {
        return CatSpecList(TransElement(yyP29->Subscript.Next),
                           TransExpr(&yyP29->Subscript.Expr, false, false));
    }
    if (yyP29->Kind == kRange) {
        if (yyP29->Range.For->Kind == kFuncCall) {
            {
                SL = CatSpecList(CatSpecList(TransElement(yyP29->Range.Next),
                                             TransExpr(&yyP29->Range.From, false, false)),
                                 TransExpr(&yyP29->Range.For, false, false));
                yyP29->Range.SynType->Array.Expr = yyP29->Range.For;
            }
            return SL;
        }
        return CatSpecList(CatSpecList(TransElement(yyP29->Range.Next),
                                       TransExpr(&yyP29->Range.From, false, false)),
                           TransExpr(&yyP29->Range.For, false, false));
    }
    PassFailed("TransElement");
}

static tTree TransTableElement(tTree yyP31, bool yyP30, tTree *yyP32)
{
    tTree TMP1, TMP2, SL;
    if (yyP31->Kind == kTableExpr) {
        {
            SL = TransExpr(&yyP31->TableExpr.Expr, false, false);
            TMP1 = mVal(yyP31->TableExpr.Pos, ElementType(yyP31), yyP31->TableExpr.Sym,
                        yyP31->TableExpr.Expr);
            Symbol(yyP31->TableExpr.Sym).CId = UniqueId('V');
            Symbol(yyP31->TableExpr.Sym).Kind = TMP1;
            Symbol(yyP31->TableExpr.Sym).Type = ElementType(yyP31);
            SL = AppendSpec(SL, TMP1);
            TMP2 = mIdentifier(yyP31->TableExpr.Pos, yyP31->TableExpr.Sym, yyP31->TableExpr.Sym);
            ElementType(TMP2) = ElementType(yyP31);
            ConstFlag(TMP2->Element) = ConstFlag(yyP31->TableElement);
            ElementalConst(TMP2) = ElementalConst(yyP31);
        }
        *yyP32 = TMP2;
        return SL;
    }
    if (Tree_IsType(yyP31, kTable)) {
        {
            tTree yyV1;
            {
                tTree T;
                tSymbol Sym = yyP31->Table.Sym;
                SL = TransExprList(yyP31->Table.ExprList, ConstFlag(yyP31->TableElement));
                yyV1 = MakeTree(kElementalExpr);
                yyV1->ElementalExpr.Pos = yyP31->Table.Pos;
                yyV1->ElementalExpr.Elemental = yyP31;
                TMP1 = yyV1;
                ExprType(TMP1) = ElementType(yyP31);
                ConstFlag(TMP1->Expr) = ConstFlag(yyP31->TableElement);
                ElementalConst(TMP1) = ElementalConst(yyP31);
                if (yyP30)
                    T = mIs(yyP31->Table.Pos, ElementType(yyP31), Sym, yyP31);
                else
                    T = mVal(yyP31->Table.Pos, ElementType(yyP31), Sym, TMP1);
                Symbol(Sym).CId = UniqueId('V');
                Symbol(Sym).Kind = T;
                Symbol(Sym).Type = T->Val.Type;
                SL = AppendSpec(SL, T);
                TMP2 = mIdentifier(yyP31->Table.Pos, Sym, Sym);
                ElementType(TMP2) = ElementType(yyP31);
                ConstFlag(TMP2->Element) = ConstFlag(yyP31->TableElement);
                ElementalConst(TMP2) = ElementalConst(yyP31);
            }
            *yyP32 = TMP2;
            {
                return SL;
            }
        }
    }
    if (yyP31->Kind == kTableSubscript) {
        {
            tTree yyV1;
            tTree yyV2;
            {
                SL = TransTableElement(yyP31->TableSubscript.Next, yyP30, &yyV1);
                yyV2 = MakeTree(kSubscript);
                yyV2->Subscript.Pos = yyP31->TableSubscript.Pos;
                yyV2->Subscript.Next = yyV1;
                yyV2->Subscript.Expr = yyP31->TableSubscript.Expr;
                TMP2 = yyV2;
                ElementType(TMP2) = TypeSubscript(yyP31->TableSubscript.Expr, ElementType(yyV1),
                                                  ExprFieldList(yyP31->TableSubscript.Expr),
                                                  yyP31->TableSubscript.Pos);
                ConstFlag(TMP2->Element) = false;
                SL = CatSpecList(SL, TransExpr(&yyP31->TableSubscript.Expr, false, false));
            }
            *yyP32 = TMP2;
            {
                return SL;
            }
        }
    }
    if (yyP31->Kind == kTableRange) {
        if (yyP31->TableRange.For->Kind == kFuncCall) {
            {
                tTree yyV1;
                tTree yyV2;
                {
                    SL = TransTableElement(yyP31->TableRange.Next, yyP30, &yyV1);
                    yyV2 = MakeTree(kRange);
                    yyV2->Range.Pos = yyP31->TableRange.Pos;
                    yyV2->Range.Next = yyV1;
                    yyV2->Range.From = yyP31->TableRange.From;
                    yyV2->Range.For = yyP31->TableRange.For;
                    TMP2 = yyV2;
                    ElementType(TMP2) = TypeRange(yyP31->TableRange.From, yyP31->TableRange.For,
                                                  ElementType(yyV1), yyP31->TableRange.Pos);
                    yyP31->TableRange.SynType->Array.Expr = yyP31->TableRange.For;
                    ConstFlag(TMP2->Element) = false;
                    SL = CatSpecList(SL,
                                     CatSpecList(TransExpr(&yyP31->TableRange.From, false, false),
                                                 TransExpr(&yyP31->TableRange.For, false, false)));
                }
                *yyP32 = TMP2;
                {
                    return SL;
                }
            }
        }
        {
            tTree yyV1;
            tTree yyV2;
            {
                SL = TransTableElement(yyP31->TableRange.Next, yyP30, &yyV1);
                yyV2 = MakeTree(kRange);
                yyV2->Range.Pos = yyP31->TableRange.Pos;
                yyV2->Range.Next = yyV1;
                yyV2->Range.From = yyP31->TableRange.From;
                yyV2->Range.For = yyP31->TableRange.For;
                TMP2 = yyV2;
                ElementType(TMP2) = TypeRange(yyP31->TableRange.From, yyP31->TableRange.For,
                                              ElementType(yyV1), yyP31->TableRange.Pos);
                ConstFlag(TMP2->Element) = false;
                SL = CatSpecList(SL, CatSpecList(TransExpr(&yyP31->TableRange.From, false, false),
                                                 TransExpr(&yyP31->TableRange.For, false, false)));
            }
            *yyP32 = TMP2;
            {
                return SL;
            }
        }
    }
    PassFailed("TransTableElement");
}

static tTree TransStringElement(tTree yyP33, tTree *yyP34)
{
    tTree TMP1;
    tTree TMP2;
    tTree SL;
    if (yyP33->Kind == kString) {
        {
            tTree yyV1;
            tTree yyV2;
            {
                tTree T;
                tSymbol Sym = yyP33->String.Sym;
                yyV1 = MakeTree(kVal);
                yyV1->Val.Pos = yyP33->String.Pos;
                yyV1->Val.Type = ExprType(yyP33);
                yyV1->Val.Sym = Sym;
                yyV1->Val.Expr = yyP33;
                T = yyV1;
                Symbol(Sym).CId = UniqueId('V');
                SymbolKind(Sym) = T;
                SymbolType(Sym) = T->Val.Type;
                yyV2 = MakeTree(kASpec);
                yyV2->ASpec.Spec = T;
                {
                    tTree yyW1;
                    yyW1 = MakeTree(kNoSpec);
                    yyV2->ASpec.Next = yyW1;
                }
                SL = yyV2;
                TMP1 = mIdentifier(yyP33->String.Pos, Sym, Sym);
                ElementType(TMP1) = ExprType(yyP33);
                ConstFlag(TMP1->Element) = IsConstExpr(yyP33);
                ElementalConst(TMP1) = StringConst(yyP33);
            }
            *yyP34 = TMP1;
            {
                return SL;
            }
        }
    }
    if (yyP33->Kind == kStringSubscript) {
        {
            tTree yyV1;
            tTree yyV2;
            {
                SL = TransStringElement(yyP33->StringSubscript.Next, &yyV1);
                yyV2 = MakeTree(kSubscript);
                yyV2->Subscript.Pos = yyP33->StringSubscript.Pos;
                yyV2->Subscript.Next = yyV1;
                yyV2->Subscript.Expr = yyP33->StringSubscript.Expr;
                TMP2 = yyV2;
                ElementType(TMP2) = TypeSubscript(yyP33->StringSubscript.Expr, ElementType(yyV1),
                                                  NoTree, yyP33->StringSubscript.Pos);
                SL = CatSpecList(SL, TransExpr(&yyP33->StringSubscript.Expr, false, false));
                ConstFlag(TMP2->Element) = false;
            }
            *yyP34 = TMP2;
            {
                return SL;
            }
        }
    }
    if (yyP33->Kind == kStringRange) {
        if (yyP33->StringRange.For->Kind == kFuncCall) {
            {
                tTree yyV1;
                tTree yyV2;
                {
                    SL = TransStringElement(yyP33->StringRange.Next, &yyV1);
                    yyV2 = MakeTree(kRange);
                    yyV2->Range.Pos = yyP33->StringRange.Pos;
                    yyV2->Range.Next = yyV1;
                    yyV2->Range.From = yyP33->StringRange.From;
                    yyV2->Range.For = yyP33->StringRange.For;
                    TMP2 = yyV2;
                    ElementType(TMP2) = TypeRange(yyP33->StringRange.From, yyP33->StringRange.For,
                                                  ElementType(yyV1), yyP33->StringRange.Pos);
                    SL = CatSpecList(SL,
                                     CatSpecList(TransExpr(&yyP33->StringRange.From, false, false),
                                                 TransExpr(&yyP33->StringRange.For, false, false)));
                    yyP33->StringRange.SynType->Array.Expr = yyP33->StringRange.For;
                    ConstFlag(TMP2->Element) = false;
                }
                *yyP34 = TMP2;
                {
                    return SL;
                }
            }
        }
        {
            tTree yyV1;
            tTree yyV2;
            {
                SL = TransStringElement(yyP33->StringRange.Next, &yyV1);
                yyV2 = MakeTree(kRange);
                yyV2->Range.Pos = yyP33->StringRange.Pos;
                yyV2->Range.Next = yyV1;
                yyV2->Range.From = yyP33->StringRange.From;
                yyV2->Range.For = yyP33->StringRange.For;
                TMP2 = yyV2;
                ElementType(TMP2) = TypeRange(yyP33->StringRange.From, yyP33->StringRange.For,
                                              ElementType(yyV1), yyP33->StringRange.Pos);
                SL = CatSpecList(SL, CatSpecList(TransExpr(&yyP33->StringRange.From, false, false),
                                                 TransExpr(&yyP33->StringRange.For, false, false)));
                ConstFlag(TMP2->Element) = false;
            }
            *yyP34 = TMP2;
            {
                return SL;
            }
        }
    }
    PassFailed("TransStringElement");
}

static tTree RecurseTableElement(tTree yyP35)
{
    tTree SL;
    if (Tree_IsType(yyP35, kTable)) {
        {
            SL = TransExprList(yyP35->Table.ExprList, IsConstExprList(yyP35->Table.ExprList));
        }
        return SL;
    }
    if (yyP35->Kind == kTableSubscript) {
        {
            SL = RecurseTableElement(yyP35->TableSubscript.Next);
            SL = CatSpecList(SL, TransExpr(&yyP35->TableSubscript.Expr, false, false));
        }
        return SL;
    }
    if (yyP35->Kind == kTableRange) {
        if (yyP35->TableRange.For->Kind == kFuncCall) {
            {
                SL = RecurseTableElement(yyP35->TableRange.Next);
                SL = CatSpecList(SL, CatSpecList(TransExpr(&yyP35->TableRange.From, false, false),
                                                 TransExpr(&yyP35->TableRange.For, false, false)));
            }
            return SL;
        }
        {
            SL = RecurseTableElement(yyP35->TableRange.Next);
            SL = CatSpecList(SL, CatSpecList(TransExpr(&yyP35->TableRange.From, false, false),
                                             TransExpr(&yyP35->TableRange.For, false, false)));
        }
        return SL;
    }
    PassFailed("RecurseTableElement");
}

static tTree RecurseStringElement(tTree yyP36)
{
    tTree SL;
    if (yyP36->Kind == kString) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kNoSpec);
                return yyV1;
            }
        }
    }
    if (yyP36->Kind == kStringSubscript) {
        {
            SL = RecurseStringElement(yyP36->StringSubscript.Next);
            SL = CatSpecList(SL, TransExpr(&yyP36->StringSubscript.Expr, false, false));
        }
        return SL;
    }
    if (yyP36->Kind == kStringRange) {
        if (yyP36->StringRange.For->Kind == kFuncCall) {
            {
                SL = RecurseStringElement(yyP36->StringRange.Next);
                SL = CatSpecList(SL, CatSpecList(TransExpr(&yyP36->StringRange.From, false, false),
                                                 TransExpr(&yyP36->StringRange.For, false, false)));
            }
            return SL;
        }
        {
            SL = RecurseStringElement(yyP36->StringRange.Next);
            SL = CatSpecList(SL, CatSpecList(TransExpr(&yyP36->StringRange.From, false, false),
                                             TransExpr(&yyP36->StringRange.For, false, false)));
        }
        return SL;
    }
    PassFailed("RecurseStringElement");
}

static tTree TransRepl(tTree yyP37)
{
    return CatSpecList(TransExpr(&yyP37->Replicator.From, false, false),
                       TransExpr(&yyP37->Replicator.For, false, false));
}

static void TransAltList(tTree yyP38)
{
    if (yyP38->Kind == kAnAlt) {
        {
            yyP38->AnAlt.SpecList = TransSpecList(yyP38->AnAlt.SpecList);
            yyP38->AnAlt.SpecList =
                CatSpecList(yyP38->AnAlt.SpecList, TransGuard(yyP38->AnAlt.Guard));
            TransAltList(yyP38->AnAlt.Next);
        }
        return;
    }
    if (yyP38->Kind == kANewAlt) {
        {
            yyP38->ANewAlt.SpecList = TransSpecList(yyP38->ANewAlt.SpecList);
            TransAltList(yyP38->ANewAlt.Next);
            TransProc(yyP38->ANewAlt.AltType);
        }
        return;
    };
}

static tTree TransGuard(tTree yyP39)
{
    tTree SL;
    if (yyP39->Kind == kAltInput) {
        {
            SL = TransExpr(&yyP39->AltInput.Expr, false, false);
            yyP39->AltInput.Input->Input.SpecList =
                TransSpecList(yyP39->AltInput.Input->Input.SpecList);
            yyP39->AltInput.Input->Input.SpecList =
                CatSpecList(yyP39->AltInput.Input->Input.SpecList,
                            TransElement(yyP39->AltInput.Input->Input.Element));
            yyP39->AltInput.Input->Input.SpecList =
                CatSpecList(yyP39->AltInput.Input->Input.SpecList,
                            TransExprList(yyP39->AltInput.Input->Input.ExprList, false));
            TransProc(yyP39->AltInput.Process);
        }
        return SL;
    }
    if (yyP39->Kind == kAltTimer) {
        {
            SL = TransExpr(&yyP39->AltTimer.Expr, false, false);
            yyP39->AltTimer.After->After.SpecList =
                TransSpecList(yyP39->AltTimer.After->After.SpecList);
            yyP39->AltTimer.After->After.SpecList =
                CatSpecList(yyP39->AltTimer.After->After.SpecList,
                            TransElement(yyP39->AltTimer.After->After.Element));
            yyP39->AltTimer.After->After.SpecList =
                CatSpecList(yyP39->AltTimer.After->After.SpecList,
                            TransExpr(&yyP39->AltTimer.After->After.Expr, false, false));
            TransProc(yyP39->AltTimer.Process);
        }
        return SL;
    }
    if (yyP39->Kind == kAltCaseIn) {
        {
            SL = TransExpr(&yyP39->AltCaseIn.Expr, false, false);
            yyP39->AltCaseIn.CaseIn->CaseIn.SpecList =
                TransSpecList(yyP39->AltCaseIn.CaseIn->CaseIn.SpecList);
            yyP39->AltCaseIn.CaseIn->CaseIn.SpecList =
                CatSpecList(yyP39->AltCaseIn.CaseIn->CaseIn.SpecList,
                            TransElement(yyP39->AltCaseIn.CaseIn->CaseIn.Element));
            yyP39->AltCaseIn.CaseIn->CaseIn.SpecList =
                CatSpecList(yyP39->AltCaseIn.CaseIn->CaseIn.SpecList,
                            TransCaseList(yyP39->AltCaseIn.CaseIn->CaseIn.CaseList));
        }
        return SL;
    }
    if (yyP39->Kind == kNoInput) {
        {
            SL = TransExpr(&yyP39->NoInput.Expr, false, false);
            TransProc(yyP39->NoInput.Process);
        }
        return SL;
    }
    PassFailed("TransGuard");
}

static void TransChoiceList(tTree yyP40)
{
    if (yyP40->Kind == kAChoice) {
        {
            yyP40->AChoice.SpecList = TransSpecList(yyP40->AChoice.SpecList);
            TransChoiceList(yyP40->AChoice.Next);
            yyP40->AChoice.SpecList =
                CatSpecList(yyP40->AChoice.SpecList, TransExprList(yyP40->AChoice.ExprList, false));
            TransProc(yyP40->AChoice.Process);
        }
        return;
    }
    if (yyP40->Kind == kANewIf) {
        {
            yyP40->ANewIf.SpecList = TransSpecList(yyP40->ANewIf.SpecList);
            TransChoiceList(yyP40->ANewIf.Next);
            TransProc(yyP40->ANewIf.IfType);
        }
        return;
    }
    if (yyP40->Kind == kNoChoice) {
        return;
    };
}

static tTree TransSpecList(tTree yyP41)
{
    tTree SL;
    if (yyP41->Kind == kASpec) {
        {
            yyP41->ASpec.Spec = TransDefIs2Func(yyP41->ASpec.Spec);
            SL = TransSpec(yyP41->ASpec.Spec);
        }
        return CatSpecList(AppendSpec(SL, yyP41->ASpec.Spec), TransSpecList(yyP41->ASpec.Next));
    }
    if (yyP41->Kind == kNoSpec) {
        return yyP41;
    }
    PassFailed("TransSpecList");
}

static tTree TransSpec(tTree yyP42)
{
    tTree SL;

    switch (yyP42->Kind) {
    case kIs:
        return TransElemental(yyP42->Is.Elemental);

    case kRetypes:
    case kReshapes:
        if (Tree_IsType(yyP42->Retypes.Elemental, kElement)) {
            return TransElement(yyP42->Retypes.Elemental);
        }
        if (Tree_IsType(yyP42->Retypes.Elemental, kTableElement)) {
            {
                tTree yyV1;
                {
                    SL = TransTableElement(yyP42->Retypes.Elemental, true, &yyV1);
                    yyP42->Retypes.Elemental = yyV1;
                }
                {
                    return SL;
                }
            }
        }
        break;
    case kVal:
        return TransExpr(&yyP42->Val.Expr, true, false);

    case kValRetypes:
    case kValReshapes:
        if (yyP42->ValRetypes.Expr->Kind == kElementalExpr) {
            return TransExpr(&yyP42->ValRetypes.Expr, false, false);
        }
        {
            if (!((IsScalarType(yyP42->ValRetypes.Type))))
                goto try_rule_6;
            {
                if (!((!IS_Mode(xxEmulate))))
                    goto try_rule_6;
            }
        }
        return TransExpr(&yyP42->ValRetypes.Expr, false, false);
    try_rule_6:;

        {
            tTree yyV1;
            tTree yyV2;
            {
                tTree TMP1, TMP2, TMP3;
                tSymbol Sym = TempSymbol(SymbolDepth(yyP42->ValRetypes.Sym));
                TMP2 = mIdentifier(yyP42->ValRetypes.Pos, Sym, Sym);
                ElementType(TMP2) = ExprType(yyP42->ValRetypes.Expr);
                ConstFlag(TMP2->Element) = false;
                yyV1 = MakeTree(kElementalExpr);
                yyV1->ElementalExpr.Pos = yyP42->ValRetypes.Pos;
                yyV1->ElementalExpr.Elemental = TMP2;
                TMP1 = yyV1;
                ExprType(TMP1) = ExprType(yyP42->ValRetypes.Expr);
                ConstFlag(TMP1->Expr) = false;
                SL = TransExpr(&yyP42->ValRetypes.Expr, false, false);
                yyV2 = MakeTree(kVal);
                yyV2->Val.Pos = yyP42->ValRetypes.Pos;
                yyV2->Val.Type = ExprType(yyP42->ValRetypes.Expr);
                yyV2->Val.Sym = Sym;
                yyV2->Val.Expr = yyP42->ValRetypes.Expr;
                SL = AppendSpec(SL, TMP3 = yyV2);
                Symbol(Sym).CId = UniqueId('V');
                SymbolKind(Sym) = TMP3;
                SymbolScope(Sym) = SymbolScope(yyP42->ValRetypes.Sym);
                SymbolType(Sym) = ExprType(yyP42->ValRetypes.Expr);
                yyP42->ValRetypes.Expr = TMP1;
            }
            {
                return SL;
            }
        }

    case kDefProc:
    case kInlineDefProc: {
        {
            yyP42->DefProc.isPar = false;
            TransProc(yyP42->DefProc.Process);
            AddCGNext(yyP42);
            Symbol(yyP42->DefProc.Sym).CId =
                PrefixId(MakeIdent("P", 1), Symbol(yyP42->DefProc.Sym).CId, '_');
        }
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }

    case kDefFunc:
    case kInlineDefFunc: {
        {
            yyP42->DefFunc.Valof->Valof.SpecList =
                TransSpecList(yyP42->DefFunc.Valof->Valof.SpecList);
            TransProc(yyP42->DefFunc.Valof->Valof.Process);
            yyP42->DefFunc.Valof->Valof.SpecList =
                CatSpecList(yyP42->DefFunc.Valof->Valof.SpecList,
                            TransExprList(yyP42->DefFunc.Valof->Valof.ExprList, false));
            AddCGNext(yyP42);
            Symbol(yyP42->DefFunc.Sym).CId =
                PrefixId(MakeIdent("F", 1), Symbol(yyP42->DefFunc.Sym).CId, '_');
        }
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }

    case kPrototypeProc: {
        {
            AddCGNext(yyP42);
            Symbol(yyP42->PrototypeProc.Sym).CId =
                PrefixId(MakeIdent("P", 1), Symbol(yyP42->PrototypeProc.Sym).CId, '_');
        }
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }

    case kPrototypeFunc: {
        {
            AddCGNext(yyP42);
            Symbol(yyP42->PrototypeFunc.Sym).CId =
                PrefixId(MakeIdent("F", 1), Symbol(yyP42->PrototypeFunc.Sym).CId, '_');
        }
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }

    case kDeclType: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }

    case kDecl: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }

    case kNullSpec: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }

    case kDefSeqPro: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }

    case kDefTagPro: {
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }

    case kHCode: {
        {
            Message("#H directive ignored : only valid at outermost scope", xxWarning,
                    yyP42->HCode.Pos);
        }
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }
    }

    {
        {
            fputs("Fallen through TransSpec with kind ", yyf);
            printf("%d", yyP42->Kind);
            fputs("\n", yyf);
        }
        {
            tTree yyV1;
            yyV1 = MakeTree(kNoSpec);
            return yyV1;
        }
    }
}

static tTree TransDefIs2Func(tTree yyP43)
{
    tTree Func;
    if (yyP43->Kind == kInlineDefIsFunc) {
        {
            Func =
                mInlineDefFunc(yyP43->InlineDefIsFunc.Pos, yyP43->InlineDefIsFunc.Sym,
                               yyP43->InlineDefIsFunc.TypeList, yyP43->InlineDefIsFunc.Formals,
                               mValof(yyP43->InlineDefIsFunc.Pos, mNoSpec(),
                                      mSkip(yyP43->InlineDefIsFunc.Pos, mNoSpec()),
                                      yyP43->InlineDefIsFunc.ExprList, yyP43->InlineDefIsFunc.Sym,
                                      Symbol(yyP43->InlineDefIsFunc.Sym).Depth));
            SymbolKind(yyP43->InlineDefIsFunc.Sym) = Func;
        }
        return Func;
    }
    if (Tree_IsType(yyP43, kDefIsFunc)) {
        {
            Func =
                mDefFunc(yyP43->DefIsFunc.Pos, yyP43->DefIsFunc.Sym, yyP43->DefIsFunc.TypeList,
                         yyP43->DefIsFunc.Formals,
                         mValof(yyP43->DefIsFunc.Pos, mNoSpec(),
                                mSkip(yyP43->DefIsFunc.Pos, mNoSpec()), yyP43->DefIsFunc.ExprList,
                                yyP43->DefIsFunc.Sym, Symbol(yyP43->DefIsFunc.Sym).Depth));
            SymbolKind(yyP43->DefIsFunc.Sym) = Func;
        }
        return Func;
    }
    return yyP43;
}

static tTree Par2Instance(tTree yyP47, tPosition yyP46, tTree yyP45, tSymbol yyP44)
{
    tTree SL, DP, EX, FL;
    {
        tTree yyV1;
        tTree yyV2;
        {
            if (yyP45 != NoTree) {
                tSymbol RS, FS;
                tTree TMP1, TMP2;
                int TMP3;

                RS = yyP45->Replicator.Sym;
                FS = RS + 1;

                SymbolKind(FS) = SymbolKind(RS);
                SymbolType(FS) = SymbolType(RS);
                Symbol(FS).CId = Symbol(RS).CId;
                Symbol(FS).Id = Symbol(RS).Id;

                TMP3 = Symbol(FS).Depth;
                Symbol(FS).Depth = Symbol(RS).Depth;
                Symbol(RS).Depth = TMP3;

                FL = mAFormal(mNoFormal(), yyP46, mByVal(), SymbolType(RS), RS);
                SymbolKind(RS) = FL;
                yyP45->Replicator.Sym = FS;

                TMP1 = mIdentifier(yyP46, FS, FS);
                ElementType(TMP1) = SymbolType(FS);
                ConstFlag(TMP1->Element) = false;

                TMP2 = mElementalExpr(yyP46, TMP1);
                ExprType(TMP2) = ElementType(TMP1);
                ConstFlag(TMP2->Expr) = false;

                EX = mAnExpr(mNoExpr(), TMP2);
                ExprType(EX) = ElementType(TMP2);
                ConstFlag(EX->AnExpr) = false;

            } else {
                EX = mNoExpr();
                FL = mNoFormal();
            }

            yyV1 = MakeTree(kDefProc);
            yyV1->DefProc.Pos = yyP46;
            yyV1->DefProc.Sym = yyP44;
            yyV1->DefProc.Formals = FL;
            yyV1->DefProc.Process = yyP47;
            DP = yyV1;
            yyV2 = MakeTree(kASpec);
            yyV2->ASpec.Spec = DP;
            {
                tTree yyW1;
                yyW1 = MakeTree(kNoSpec);
                yyV2->ASpec.Next = yyW1;
            }
            SL = TransSpecList(yyV2);
            DP->DefProc.isPar = true;
            DP->DefProc.ATOMIC = yyP47->Process.ATOMIC;
            SymbolKind(DP->DefProc.Sym) = DP;
            DP->DefProc.PUOut = CreateUsage(yyP46);
            Include(&DP->DefProc.PUOut->R, yyP44);
        }
        {
            tTree yyV3;
            yyV3 = MakeTree(kInstance);
            yyV3->Instance.Pos = yyP46;
            yyV3->Instance.SpecList = SL;
            yyV3->Instance.Sym = yyP44;
            yyV3->Instance.ExprList = EX;
            return yyV3;
        }
    }
}

static tTree CatSpecList(tTree yyP49, tTree yyP48)
{
    if (yyP49->Kind == kNoSpec) {
        return yyP48;
    }
    if (yyP49->Kind == kASpec) {
        {
            yyP49->ASpec.Next = CatSpecList(yyP49->ASpec.Next, yyP48);
        }
        return yyP49;
    }
    PassFailed("CatSpecList");
}

static tTree AppendSpec(tTree yyP51, tTree yyP50)
{
    if (yyP51->Kind == kNoSpec) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kASpec);
                yyV1->ASpec.Spec = yyP50;
                yyV1->ASpec.Next = yyP51;
                return yyV1;
            }
        }
    }
    if (yyP51->Kind == kASpec) {
        {
            yyP51->ASpec.Next = AppendSpec(yyP51->ASpec.Next, yyP50);
        }
        return yyP51;
    }
    PassFailed("AppendSpec");
}

static tTree ForceTypeList(tTree yyP52)
{
    if (yyP52->Kind == kAType) {
        return yyP52;
    }
    {
        {
            tTree yyV1;
            yyV1 = MakeTree(kAType);
            {
                tTree yyW1;
                yyW1 = MakeTree(kNoType);
                yyV1->AType.Next = yyW1;
            }
            yyV1->AType.Type = yyP52;
            return yyV1;
        }
    }
}

static int CountTypeList(tTree yyP53)
{
    if (yyP53->Kind == kNoType) {
        return 0;
    }
    if (yyP53->Kind == kAType) {
        return CountTypeList(yyP53->AType.Next) + 1;
    }
    PassFailed("CountTypeList");
}

static tTree SimplifyTableElement(tTree E)
{
    {
        if (!((ConstFlag(E->TableElement))))
            goto try_rule_1;
    }
    return E;
try_rule_1:;

    if (Tree_IsType(E, kTable)) {
        return E;
    }
    if (E->Kind == kTableExpr) {
        return E;
    }
    if (E->Kind == kTableSubscript) {
        {
            E->TableSubscript.Next =
                EnsureTableElement(SimplifyTableElement(E->TableSubscript.Next));
            if (!((false)))
                goto try_rule_4;
        }
        return E;
    try_rule_4:;

        if (Tree_IsType(E->TableSubscript.Next, kTable)) {
            {
                if (!((IsConstInt(E->TableSubscript.Expr))))
                    goto try_rule_5;
            }
            return EvalExprListSubscript(E->TableSubscript.Next->Table.ExprList,
                                         ValConstInt(E->TableSubscript.Expr));
        try_rule_5:;
        }
        return E;
    }
    if (E->Kind == kTableRange) {
        {
            E->TableRange.Next = EnsureTableElement(SimplifyTableElement(E->TableRange.Next));
            if (!((false)))
                goto try_rule_7;
        }
        return E;
    try_rule_7:;

        if (Tree_IsType(E->TableRange.Next, kTable)) {
            {
                if (!((IsConstInt(E->TableRange.From))))
                    goto try_rule_8;
                {
                    if (!((IsConstInt(E->TableRange.For))))
                        goto try_rule_8;
                    {
                        E->TableRange.Next->Table.ExprList = EvalExprListConstantSlice(
                            E->TableRange.Next->Table.ExprList, ValConstInt(E->TableRange.From),
                            ValConstInt(E->TableRange.For));
                        ExprType(E->TableRange.Next) = ExprType(E);
                    }
                }
            }
            return E->TableRange.Next;
        try_rule_8:;

            {
                if (!((IsConstInt(E->TableRange.From))))
                    goto try_rule_9;
                {
                    E->TableRange.Next->Table.ExprList = EvalExprListVariableSlice(
                        E->TableRange.Next->Table.ExprList, ValConstInt(E->TableRange.From));
                    ExprType(E->TableRange.Next) = ReduceOneDimArraySize(
                        ExprType(E->TableRange.Next), ValConstInt(E->TableRange.From));
                    E->TableRange.From->Const.Value.Number = 0;
                    ValConstInt(E->TableRange.From) = 0;
                }
            }
            return E;
        try_rule_9:;
        }
        return E;
    }
    PassFailed("SimplifyTableElement");
}

static tTree SimplifyStringElement(tTree E)
{
    {
        if (!((IsConstExpr(E))))
            goto try_rule_1;
    }
    return E;
try_rule_1:;

    if (E->Kind == kString) {
        return E;
    }
    if (E->Kind == kStringSubscript) {
        {
            E->StringSubscript.Next =
                EnsureStringElement(SimplifyStringElement(E->StringSubscript.Next));
            if (!((false)))
                goto try_rule_3;
        }
        return E;
    try_rule_3:;

        if (E->StringSubscript.Next->Kind == kString) {
            {
                if (!((IsConstInt(E->StringSubscript.Expr))))
                    goto try_rule_4;
            }
            return EvalStringSubscript(E->StringSubscript.Next,
                                       ValConstInt(E->StringSubscript.Expr));
        try_rule_4:;
        }
        return E;
    }
    if (E->Kind == kStringRange) {
        {
            E->StringRange.Next = EnsureStringElement(SimplifyStringElement(E->StringRange.Next));
            if (!((false)))
                goto try_rule_6;
        }
        return E;
    try_rule_6:;

        if (E->StringRange.Next->Kind == kString) {
            {
                if (!((IsConstInt(E->StringRange.From))))
                    goto try_rule_7;
                {
                    if (!((IsConstInt(E->StringRange.For))))
                        goto try_rule_7;
                    {
                        E->StringRange.Next = EvalStringConstantSlice(
                            E->StringRange.Next, ValConstInt(E->StringRange.From),
                            ValConstInt(E->StringRange.For));
                        ExprType(E->StringRange.Next) = ExprType(E);
                    }
                }
            }
            return E->StringRange.Next;
        try_rule_7:;
        }
        if (E->StringRange.Next->Kind == kString) {
            {
                if (!((IsConstInt(E->StringRange.From))))
                    goto try_rule_8;
                {
                    E->StringRange.Next = EvalStringVariableSlice(E->StringRange.Next,
                                                                  ValConstInt(E->StringRange.From));
                    ExprType(E->StringRange.Next) = ReduceOneDimArraySize(
                        ExprType(E->StringRange.Next), ValConstInt(E->StringRange.From));
                    E->StringRange.From->Const.Value.Number = 0;
                    ValConstInt(E->StringRange.From) = 0;
                }
            }
            return E;
        try_rule_8:;
        }
        return E;
    }
    PassFailed("SimplifyStringElement");
}

static tTree EvalExprListSubscript(tTree yyP55, int yyP54)
{
    if (yyP55->Kind == kAnExpr) {
        {
            if (!((yyP54 == 0)))
                goto try_rule_1;
        }
        return yyP55->AnExpr.Expr;
    try_rule_1:;

        {
            if (!((yyP54 > 0)))
                goto try_rule_2;
        }
        return EvalExprListSubscript(yyP55->AnExpr.Next, yyP54 - 1);
    try_rule_2:;
    }
    PassFailed("EvalExprListSubscript");
}

static tTree EvalExprListConstantSlice(tTree yyP58, int yyP57, int yyP56)
{
    if (yyP58->Kind == kAnExpr) {
        {
            {
                if (!((yyP56 == 0)))
                    goto try_rule_1;
            }
            {
                tTree yyV1;
                yyV1 = MakeTree(kNoExpr);
                return yyV1;
            }
        }
    try_rule_1:;

        {
            tTree yyV1;
            {
                if (!((yyP57 == 0)))
                    goto try_rule_2;
                {
                    if (!((yyP56 == 1)))
                        goto try_rule_2;
                    {
                        yyV1 = MakeTree(kNoExpr);
                        yyP58->AnExpr.Next = yyV1;
                    }
                }
            }
            {
                return yyP58;
            }
        }
    try_rule_2:;

        {
            if (!((yyP57 == 0)))
                goto try_rule_3;
            {
                if (!((yyP56 > 1)))
                    goto try_rule_3;
                {
                    yyP58->AnExpr.Next =
                        EvalExprListConstantSlice(yyP58->AnExpr.Next, yyP57, yyP56 - 1);
                }
            }
        }
        return yyP58;
    try_rule_3:;

        {
            if (!((yyP57 > 0)))
                goto try_rule_4;
        }
        return EvalExprListConstantSlice(yyP58->AnExpr.Next, yyP57 - 1, yyP56);
    try_rule_4:;
    }
    PassFailed("EvalExprListConstantSlice");
}

static tTree EvalExprListVariableSlice(tTree yyP60, int yyP59)
{
    {
        if (!((yyP59 == 0)))
            goto try_rule_1;
    }
    return yyP60;
try_rule_1:;

    if (yyP60->Kind == kAnExpr) {
        {
            if (!((yyP59 > 0)))
                goto try_rule_2;
        }
        return EvalExprListVariableSlice(yyP60->AnExpr.Next, yyP59 - 1);
    try_rule_2:;
    }
    PassFailed("EvalExprListVariableSlice");
}

static tTree EvalStringSubscript(tTree yyP62, int yyP61)
{
    char c;
    char *tmp;
    tTree TMP;
    tValue v;
    {
        int len = LengthSt(yyP62->String.Value);
        if ((tmp = malloc((len == 0) ? 1 : len + 1)) == NULL)
            Message("Out of heap allocating string", xxError, yyP62->String.Pos);
        StGetString(yyP62->String.Value, tmp);
        c = tmp[yyP61];
        free(tmp);

        v.Number = c;
        TMP = mConst(yyP62->String.Pos, v, mByte());
        ConstFlag(TMP->Expr) = true;
        ValConstInt(TMP) = c;
        ExprType(TMP) = mByte();
    }
    return TMP;
}

static tTree EvalStringConstantSlice(tTree yyP65, int yyP64, int yyP63)
{
    char *tmp;
    {
        int len = LengthSt(yyP65->String.Value);
        if ((tmp = malloc((len == 0) ? 1 : len + 1)) == NULL)
            Message("Out of heap allocating string", xxError, yyP65->String.Pos);
        StGetString(yyP65->String.Value, tmp);
        yyP65->String.Value = PutString(&tmp[yyP64], yyP63);
        free(tmp);
    }
    return yyP65;
}

static tTree EvalStringVariableSlice(tTree yyP67, int yyP66)
{
    char *tmp;
    {
        int len = LengthSt(yyP67->String.Value);
        if ((tmp = malloc((len == 0) ? 1 : len + 1)) == NULL)
            Message("Out of heap allocating string", xxError, yyP67->String.Pos);
        StGetString(yyP67->String.Value, tmp);
        yyP67->String.Value = PutString(&tmp[yyP66], LengthSt(yyP67->String.Value) - yyP66);
        free(tmp);
    }
    return yyP67;
}

static tTree ReduceOneDimArraySize(tTree yyP69, int yyP68)
{
    if (Tree_IsType(yyP69, kArray)) {
        if (yyP69->Array.Expr->Kind == kConst) {
            {
                yyP69->Array.Expr->Const.Value.Number =
                    yyP69->Array.Expr->Const.Value.Number - yyP68;
            }
            return yyP69;
        }
    }
    PassFailed("ReduceOneDimArraySize");
}

static tTree EnsureTableElement(tTree yyP70)
{
    if (Tree_IsType(yyP70, kTableElement)) {
        return yyP70;
    }
    if (yyP70->Kind == kElementalExpr) {
        if (Tree_IsType(yyP70->ElementalExpr.Elemental, kTableElement)) {
            return yyP70->ElementalExpr.Elemental;
        }
    }
    PassFailed("EnsureTableElement");
}

static tTree EnsureStringElement(tTree yyP71)
{
    if (Tree_IsType(yyP71, kStringElement)) {
        return yyP71;
    }
    PassFailed("EnsureStringElement");
}

static void AddCGNext(tTree T)
{
    static tTree CGLast;
    if (T->Kind == kStart) {
        {
            CGLast = NoTree;
        }
        return;
    }
    {
        if (!((CGLast == NoTree)))
            goto try_rule_2;
        {
            TreeRoot->Start.CGNext = T;
            CGLast = T;
            SetCGNext(T, TreeRoot);
        }
    }
    return;
try_rule_2:;

    {
        SetCGNext(CGLast, T);
        CGLast = T;
        SetCGNext(T, TreeRoot);
    }
    return;

    ;
}

static void SetCGNext(tTree T, tTree N)
{
    if (Tree_IsType(T, kDefAProc)) {
        {
            T->DefAProc.CGNext = N;
        }
        return;
    }
    if (Tree_IsType(T, kDefAFunc)) {
        {
            T->DefAFunc.CGNext = N;
        }
        return;
    }
    if (T->Kind == kHCode) {
        {
            T->HCode.CGNext = N;
        }
        return;
    };
}
