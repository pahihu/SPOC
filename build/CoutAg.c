/* Evaluate code generation attributes before emission. */

#include "CoutAg.h"

/*{{{  void writetVUsage(tVUsage a)*/
void writetVUsage(tVUsage a)
{
    fprintf(yyf, "A=");
    if (a & xxAtomic)
        fprintf(yyf, "y");
    else
        fprintf(yyf, "n");

    fprintf(yyf, ",L=");
    if ((a & (xxLRead | xxLWrite)) == 0)
        fprintf(yyf, "None");
    if (a & xxLRead)
        fprintf(yyf, "Rd");
    if (a & xxLWrite)
        fprintf(yyf, "Wr");

    fprintf(yyf, ",NL=");
    if ((a & (xxNLRead | xxNLWrite)) == 0)
        fprintf(yyf, "None");
    if (a & xxNLRead)
        fprintf(yyf, "Rd");
    if (a & xxNLWrite)
        fprintf(yyf, "Wr");
}

/*}}}*/

static void PrepareCodeInOrder(tTree node);

void CoutAg(tTree node)
{
    PrepareCodeInOrder(node);
}

static void PrepareCodeInOrder(tTree node)
{
    switch (node->Kind) {    case kStart:
        node->Start.Process->Process.Parent = 0;
        node->Start.Process->Process.TLA = Tree_IsType(node->Start.Process, kAltType);
        PrepareCodeInOrder(node->Start.Process);
        break;

    case kSpecList:
        node->SpecList.DCL = 0;
        break;

    case kNoSpec:
        node->NoSpec.DCL = 0;
        break;

    case kASpec:
        node->ASpec.Spec->Spec.AtomicSpec = node->ASpec.AtomicSpec;
        node->ASpec.Spec->Spec.Parent = node->ASpec.Parent;
        PrepareCodeInOrder(node->ASpec.Spec);
        node->ASpec.Next->SpecList.AtomicSpec = node->ASpec.AtomicSpec;
        node->ASpec.Next->SpecList.Parent = node->ASpec.Parent;
        PrepareCodeInOrder(node->ASpec.Next);
        node->ASpec.DCL = CountSpec(node->ASpec.Spec) + node->ASpec.Next->SpecList.DCL;
        break;

    case kDeclType:
        node->DeclType.Type->Type.D = 0;
        PrepareCodeInOrder(node->DeclType.Type);
        break;

    case kDecl:
        node->Decl.IdList->IdList.AtomicSpec = node->Decl.AtomicSpec;
        node->Decl.IdList->IdList.Parent = node->Decl.Parent;
        PrepareCodeInOrder(node->Decl.IdList);
        node->Decl.Type->Type.D = 0;
        PrepareCodeInOrder(node->Decl.Type);
        break;

    case kIs:
        node->Is.Elemental->Elemental.Parent = node->Is.Parent;
        PrepareCodeInOrder(node->Is.Elemental);
        node->Is.Type->Type.D = 0;
        PrepareCodeInOrder(node->Is.Type);
        if (node->Is.AtomicSpec)
            AddVUsage(node->Is.Sym, xxAtomic);
        ;
        break;

    case kAVal:
        node->AVal.Expr->Expr.Parent = node->AVal.Parent;
        PrepareCodeInOrder(node->AVal.Expr);
        node->AVal.Type->Type.D = 0;
        PrepareCodeInOrder(node->AVal.Type);
        break;

    case kVal:
        node->Val.Expr->Expr.Parent = node->Val.Parent;
        PrepareCodeInOrder(node->Val.Expr);
        node->Val.Type->Type.D = 0;
        PrepareCodeInOrder(node->Val.Type);
        if (node->Val.AtomicSpec)
            AddVUsage(node->Val.Sym, xxAtomic);
        ;
        break;

    case kValRetypes:
        node->ValRetypes.Expr->Expr.Parent = node->ValRetypes.Parent;
        PrepareCodeInOrder(node->ValRetypes.Expr);
        node->ValRetypes.Type->Type.D = 0;
        PrepareCodeInOrder(node->ValRetypes.Type);
        if (node->ValRetypes.AtomicSpec)
            AddVUsage(node->ValRetypes.Sym, xxAtomic);
        ;
        break;

    case kValReshapes:
        node->ValReshapes.Expr->Expr.Parent = node->ValReshapes.Parent;
        PrepareCodeInOrder(node->ValReshapes.Expr);
        node->ValReshapes.Type->Type.D = 0;
        PrepareCodeInOrder(node->ValReshapes.Type);
        if (node->ValReshapes.AtomicSpec)
            AddVUsage(node->ValReshapes.Sym, xxAtomic);
        ;
        break;

    case kRetypes:
        node->Retypes.Elemental->Elemental.Parent = node->Retypes.Parent;
        PrepareCodeInOrder(node->Retypes.Elemental);
        node->Retypes.Type->Type.D = 0;
        PrepareCodeInOrder(node->Retypes.Type);
        if (node->Retypes.AtomicSpec)
            AddVUsage(node->Retypes.Sym, xxAtomic);
        ;
        break;

    case kReshapes:
        node->Reshapes.Elemental->Elemental.Parent = node->Reshapes.Parent;
        PrepareCodeInOrder(node->Reshapes.Elemental);
        node->Reshapes.Type->Type.D = 0;
        PrepareCodeInOrder(node->Reshapes.Type);
        if (node->Reshapes.AtomicSpec)
            AddVUsage(node->Reshapes.Sym, xxAtomic);
        ;
        break;

    case kDefSeqPro:
        PrepareCodeInOrder(node->DefSeqPro.SeqProList);
        break;

    case kDefTagPro:
        PrepareCodeInOrder(node->DefTagPro.TagProList);
        break;

    case kDefAProc:
        node->DefAProc.Formals->Formals.AtomicSpec = node->DefAProc.AtomicSpec;
        node->DefAProc.Formals->Formals.Parent = node->DefAProc.Parent;
        PrepareCodeInOrder(node->DefAProc.Formals);
        if (IsAtomicProc(node))
            AddVUsage(node->DefAProc.Sym, xxAtomic);
        ;
        break;

    case kDefProc:
        node->DefProc.Process->Process.Parent = node->DefProc.Sym;
        node->DefProc.Process->Process.TLA = Tree_IsType(node->DefProc.Process, kAltType);
        PrepareCodeInOrder(node->DefProc.Process);
        node->DefProc.Formals->Formals.AtomicSpec = IsAtomicProc(node) && !IsParProc(node);
        node->DefProc.Formals->Formals.Parent = node->DefProc.Sym;
        PrepareCodeInOrder(node->DefProc.Formals);
        if (IsAtomicProc(node))
            AddVUsage(node->DefProc.Sym, xxAtomic);
        ;
        break;

    case kInlineDefProc:
        node->InlineDefProc.Process->Process.Parent = node->InlineDefProc.Sym;
        node->InlineDefProc.Process->Process.TLA =
            Tree_IsType(node->InlineDefProc.Process, kAltType);
        PrepareCodeInOrder(node->InlineDefProc.Process);
        node->InlineDefProc.Formals->Formals.AtomicSpec = IsAtomicProc(node) && !IsParProc(node);
        node->InlineDefProc.Formals->Formals.Parent = node->InlineDefProc.Sym;
        PrepareCodeInOrder(node->InlineDefProc.Formals);
        if (IsAtomicProc(node))
            AddVUsage(node->InlineDefProc.Sym, xxAtomic);
        ;
        break;

    case kPrototypeProc:
        node->PrototypeProc.Formals->Formals.AtomicSpec = node->PrototypeProc.AtomicSpec;
        node->PrototypeProc.Formals->Formals.Parent = node->PrototypeProc.Sym;
        PrepareCodeInOrder(node->PrototypeProc.Formals);
        if (IsAtomicProc(node))
            AddVUsage(node->PrototypeProc.Sym, xxAtomic);
        ;
        break;

    case kDefAFunc:
        node->DefAFunc.Formals->Formals.AtomicSpec = node->DefAFunc.AtomicSpec;
        node->DefAFunc.Formals->Formals.Parent = node->DefAFunc.Parent;
        PrepareCodeInOrder(node->DefAFunc.Formals);
        node->DefAFunc.TypeList->TypeList.D = 0;
        PrepareCodeInOrder(node->DefAFunc.TypeList);
        AddVUsage(node->DefAFunc.Sym, xxAtomic);
        ;
        break;

    case kDefFunc:
        node->DefFunc.Valof->Valof.Parent = node->DefFunc.Sym;
        PrepareCodeInOrder(node->DefFunc.Valof);
        node->DefFunc.Formals->Formals.AtomicSpec = true;
        node->DefFunc.Formals->Formals.Parent = node->DefFunc.Sym;
        PrepareCodeInOrder(node->DefFunc.Formals);
        node->DefFunc.TypeList->TypeList.D = 0;
        PrepareCodeInOrder(node->DefFunc.TypeList);
        AddVUsage(node->DefFunc.Sym, xxAtomic);
        ;
        break;

    case kInlineDefFunc:
        node->InlineDefFunc.Valof->Valof.Parent = node->InlineDefFunc.Sym;
        PrepareCodeInOrder(node->InlineDefFunc.Valof);
        node->InlineDefFunc.Formals->Formals.AtomicSpec = true;
        node->InlineDefFunc.Formals->Formals.Parent = node->InlineDefFunc.Sym;
        PrepareCodeInOrder(node->InlineDefFunc.Formals);
        node->InlineDefFunc.TypeList->TypeList.D = 0;
        PrepareCodeInOrder(node->InlineDefFunc.TypeList);
        AddVUsage(node->InlineDefFunc.Sym, xxAtomic);
        ;
        break;

    case kDefIsFunc:
        node->DefIsFunc.ExprList->ExprList.Parent = node->DefIsFunc.Sym;
        PrepareCodeInOrder(node->DefIsFunc.ExprList);
        node->DefIsFunc.Formals->Formals.AtomicSpec = node->DefIsFunc.AtomicSpec;
        node->DefIsFunc.Formals->Formals.Parent = node->DefIsFunc.Sym;
        PrepareCodeInOrder(node->DefIsFunc.Formals);
        node->DefIsFunc.TypeList->TypeList.D = 0;
        PrepareCodeInOrder(node->DefIsFunc.TypeList);
        AddVUsage(node->DefIsFunc.Sym, xxAtomic);
        ;
        break;

    case kInlineDefIsFunc:
        node->InlineDefIsFunc.ExprList->ExprList.Parent = node->InlineDefIsFunc.Sym;
        PrepareCodeInOrder(node->InlineDefIsFunc.ExprList);
        node->InlineDefIsFunc.Formals->Formals.AtomicSpec = node->InlineDefIsFunc.AtomicSpec;
        node->InlineDefIsFunc.Formals->Formals.Parent = node->InlineDefIsFunc.Sym;
        PrepareCodeInOrder(node->InlineDefIsFunc.Formals);
        node->InlineDefIsFunc.TypeList->TypeList.D = 0;
        PrepareCodeInOrder(node->InlineDefIsFunc.TypeList);
        AddVUsage(node->InlineDefIsFunc.Sym, xxAtomic);
        ;
        break;

    case kPrototypeFunc:
        node->PrototypeFunc.Formals->Formals.AtomicSpec = node->PrototypeFunc.AtomicSpec;
        node->PrototypeFunc.Formals->Formals.Parent = node->PrototypeFunc.Sym;
        PrepareCodeInOrder(node->PrototypeFunc.Formals);
        node->PrototypeFunc.TypeList->TypeList.D = 0;
        PrepareCodeInOrder(node->PrototypeFunc.TypeList);
        AddVUsage(node->PrototypeFunc.Sym, xxAtomic);
        ;
        break;

    case kAFormal:
        if (node->AFormal.AtomicSpec)
            AddVUsage(node->AFormal.Sym, xxAtomic);
        ;
        node->AFormal.Type->Type.D = 0;
        PrepareCodeInOrder(node->AFormal.Type);
        PrepareCodeInOrder(node->AFormal.By);
        node->AFormal.Next->Formals.AtomicSpec = node->AFormal.AtomicSpec;
        node->AFormal.Next->Formals.Parent = node->AFormal.Parent;
        PrepareCodeInOrder(node->AFormal.Next);
        break;

    case kReplicator:
        AddVUsage(node->Replicator.Sym, xxLWrite);
        if (node->Replicator.AtomicSpec)
            AddVUsage(node->Replicator.Sym, xxAtomic);
        ;
        node->Replicator.For->Expr.Parent = node->Replicator.Parent;
        PrepareCodeInOrder(node->Replicator.For);
        node->Replicator.From->Expr.Parent = node->Replicator.Parent;
        PrepareCodeInOrder(node->Replicator.From);
        break;

    case kATagPro:
        PrepareCodeInOrder(node->ATagPro.SeqProList);
        PrepareCodeInOrder(node->ATagPro.Next);
        break;

    case kAnId:
        if (node->AnId.AtomicSpec)
            AddVUsage(node->AnId.Sym, xxAtomic);
        ;
        node->AnId.Next->IdList.AtomicSpec = node->AnId.AtomicSpec;
        node->AnId.Next->IdList.Parent = node->AnId.Parent;
        PrepareCodeInOrder(node->AnId.Next);
        break;

    case kArray:
        node->Array.Expr->Expr.Parent = 0;
        PrepareCodeInOrder(node->Array.Expr);
        node->Array.Type->Type.D = node->Array.D + 1;
        PrepareCodeInOrder(node->Array.Type);
        break;

    case kUserArray:
        node->UserArray.Type->Type.D = node->UserArray.D + 1;
        PrepareCodeInOrder(node->UserArray.Type);
        node->UserArray.Expr->Expr.Parent = 0;
        PrepareCodeInOrder(node->UserArray.Expr);
        break;

    case kChan:
        PrepareCodeInOrder(node->Chan.Protocol);
        break;

    case kUserStructTypes:
        PrepareCodeInOrder(node->UserStructTypes.FieldList);
        break;

    case kUserDataTypes:
        PrepareCodeInOrder(node->UserDataTypes.FieldList);
        break;

    case kUserRecord:
        PrepareCodeInOrder(node->UserRecord.FieldList);
        break;

    case kUserPackedRecord:
        PrepareCodeInOrder(node->UserPackedRecord.FieldList);
        break;

    case kUserUnion:
        PrepareCodeInOrder(node->UserUnion.FieldList);
        break;

    case kUserChanRecord:
        PrepareCodeInOrder(node->UserChanRecord.FieldList);
        break;

    case kAType:
        node->AType.Next->TypeList.D = node->AType.D;
        PrepareCodeInOrder(node->AType.Next);
        node->AType.Type->Type.D = 0;
        PrepareCodeInOrder(node->AType.Type);
        break;

    case kAField:
        node->AField.Type->Type.D = 0;
        PrepareCodeInOrder(node->AField.Type);
        PrepareCodeInOrder(node->AField.Next);
        break;

    case kSimple:
        node->Simple.Type->Type.D = 0;
        PrepareCodeInOrder(node->Simple.Type);
        break;

    case kCounted:
        node->Counted.Type->Type.D = 0;
        PrepareCodeInOrder(node->Counted.Type);
        node->Counted.Length->Type.D = 0;
        PrepareCodeInOrder(node->Counted.Length);
        break;

    case kASeqPro:
        PrepareCodeInOrder(node->ASeqPro.Next);
        PrepareCodeInOrder(node->ASeqPro.Protocol);
        break;

    case kBinary:
        PrepareCodeInOrder(node->Binary.Op);
        node->Binary.Rop->Expr.Parent = node->Binary.Parent;
        PrepareCodeInOrder(node->Binary.Rop);
        node->Binary.Lop->Expr.Parent = node->Binary.Parent;
        PrepareCodeInOrder(node->Binary.Lop);
        break;

    case kUnary:
        PrepareCodeInOrder(node->Unary.Op);
        node->Unary.Expr->Expr.Parent = node->Unary.Parent;
        PrepareCodeInOrder(node->Unary.Expr);
        break;

    case kConst:
        node->Const.Type->Type.D = 0;
        PrepareCodeInOrder(node->Const.Type);
        break;

    case kValof:
        node->Valof.ExprList->ExprList.Parent = node->Valof.Parent;
        PrepareCodeInOrder(node->Valof.ExprList);
        node->Valof.Process->Process.Parent = node->Valof.Parent;
        node->Valof.Process->Process.TLA = Tree_IsType(node->Valof.Process, kAltType);
        PrepareCodeInOrder(node->Valof.Process);
        node->Valof.SpecList->SpecList.AtomicSpec = IsAtomic(node->Valof.Process);
        node->Valof.SpecList->SpecList.Parent = node->Valof.Parent;
        PrepareCodeInOrder(node->Valof.SpecList);
        break;

    case kFuncCall:
        node->FuncCall.ExprList->ExprList.Parent = node->FuncCall.Parent;
        PrepareCodeInOrder(node->FuncCall.ExprList);
        AddVUsage(node->FuncCall.Sym, xxAccess);
        ;
        break;

    case kElementalExpr:
        node->ElementalExpr.Elemental->Elemental.Parent = node->ElementalExpr.Parent;
        PrepareCodeInOrder(node->ElementalExpr.Elemental);
        break;

    case kConvert:
        node->Convert.Expr->Expr.Parent = node->Convert.Parent;
        PrepareCodeInOrder(node->Convert.Expr);
        node->Convert.Type->Type.D = 0;
        PrepareCodeInOrder(node->Convert.Type);
        break;

    case kRound:
        node->Round.Expr->Expr.Parent = node->Round.Parent;
        PrepareCodeInOrder(node->Round.Expr);
        node->Round.Type->Type.D = 0;
        PrepareCodeInOrder(node->Round.Type);
        break;

    case kTrunc:
        node->Trunc.Expr->Expr.Parent = node->Trunc.Parent;
        PrepareCodeInOrder(node->Trunc.Expr);
        node->Trunc.Type->Type.D = 0;
        PrepareCodeInOrder(node->Trunc.Type);
        break;

    case kMostPos:
        node->MostPos.Type->Type.D = 0;
        PrepareCodeInOrder(node->MostPos.Type);
        break;

    case kMostNeg:
        node->MostNeg.Type->Type.D = 0;
        PrepareCodeInOrder(node->MostNeg.Type);
        break;

    case kCountArray:
        node->CountArray.Expr->Expr.Parent = node->CountArray.Parent;
        PrepareCodeInOrder(node->CountArray.Expr);
        node->CountArray.Length->Expr.Parent = node->CountArray.Parent;
        PrepareCodeInOrder(node->CountArray.Length);
        break;

    case kBytesInType:
        node->BytesInType.Type->Type.D = 0;
        PrepareCodeInOrder(node->BytesInType.Type);
        break;

    case kBytesInExpr:
        node->BytesInExpr.Expr->Expr.Parent = node->BytesInExpr.Parent;
        PrepareCodeInOrder(node->BytesInExpr.Expr);
        break;

    case kSizeOf:
        node->SizeOf.Type->Type.D = 0;
        PrepareCodeInOrder(node->SizeOf.Type);
        break;

    case kOffsetOf:
        node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.Parent = node->OffsetOf.Parent;
        PrepareCodeInOrder(node->OffsetOf.UnmappedIdentifier);
        node->OffsetOf.Type->Type.D = 0;
        PrepareCodeInOrder(node->OffsetOf.Type);
        break;

    case kString:
        node->String.Type->Type.D = 0;
        PrepareCodeInOrder(node->String.Type);
        break;

    case kStringSubscript:
        node->StringSubscript.Expr->Expr.Parent = node->StringSubscript.Parent;
        PrepareCodeInOrder(node->StringSubscript.Expr);
        node->StringSubscript.Next->StringElement.Parent = node->StringSubscript.Parent;
        PrepareCodeInOrder(node->StringSubscript.Next);
        break;

    case kStringRange:
        node->StringRange.For->Expr.Parent = node->StringRange.Parent;
        PrepareCodeInOrder(node->StringRange.For);
        node->StringRange.From->Expr.Parent = node->StringRange.Parent;
        PrepareCodeInOrder(node->StringRange.From);
        node->StringRange.Next->StringElement.Parent = node->StringRange.Parent;
        PrepareCodeInOrder(node->StringRange.Next);
        break;

    case kTable:
        node->Table.ExprList->ExprList.Parent = node->Table.Parent;
        PrepareCodeInOrder(node->Table.ExprList);
        break;

    case kUserLiteral:
        node->UserLiteral.Type->Type.D = 0;
        PrepareCodeInOrder(node->UserLiteral.Type);
        node->UserLiteral.ExprList->ExprList.Parent = node->UserLiteral.Parent;
        PrepareCodeInOrder(node->UserLiteral.ExprList);
        break;

    case kTableExpr:
        node->TableExpr.Expr->Expr.Parent = node->TableExpr.Parent;
        PrepareCodeInOrder(node->TableExpr.Expr);
        break;

    case kTableSubscript:
        node->TableSubscript.Expr->Expr.Parent = node->TableSubscript.Parent;
        PrepareCodeInOrder(node->TableSubscript.Expr);
        node->TableSubscript.Next->TableElement.Parent = node->TableSubscript.Parent;
        PrepareCodeInOrder(node->TableSubscript.Next);
        break;

    case kTableRange:
        node->TableRange.For->Expr.Parent = node->TableRange.Parent;
        PrepareCodeInOrder(node->TableRange.For);
        node->TableRange.From->Expr.Parent = node->TableRange.Parent;
        PrepareCodeInOrder(node->TableRange.From);
        node->TableRange.Next->TableElement.Parent = node->TableRange.Parent;
        PrepareCodeInOrder(node->TableRange.Next);
        break;

    case kIdentifier:
        if (IsLVIdent(node)) {
            AddWVUsage(node->Identifier.Sym, node->Identifier.Parent);
        } else {
            AddRVUsage(node->Identifier.Sym, node->Identifier.Parent);
        };
        break;

    case kUnmappedIdentifier:
        if (IsLVIdent(node)) {
            AddWVUsage(node->UnmappedIdentifier.Sym, node->UnmappedIdentifier.Parent);
        } else {
            AddRVUsage(node->UnmappedIdentifier.Sym, node->UnmappedIdentifier.Parent);
        };
        break;

    case kElementAccess:
        node->ElementAccess.Next->Element.Parent = node->ElementAccess.Parent;
        PrepareCodeInOrder(node->ElementAccess.Next);
        break;

    case kSubscript:
        node->Subscript.Expr->Expr.Parent = node->Subscript.Parent;
        PrepareCodeInOrder(node->Subscript.Expr);
        node->Subscript.Next->Element.Parent = node->Subscript.Parent;
        PrepareCodeInOrder(node->Subscript.Next);
        break;

    case kRange:
        node->Range.For->Expr.Parent = node->Range.Parent;
        PrepareCodeInOrder(node->Range.For);
        node->Range.From->Expr.Parent = node->Range.Parent;
        PrepareCodeInOrder(node->Range.From);
        node->Range.Next->Element.Parent = node->Range.Parent;
        PrepareCodeInOrder(node->Range.Next);
        break;

    case kAnExpr:
        node->AnExpr.Next->ExprList.Parent = node->AnExpr.Parent;
        PrepareCodeInOrder(node->AnExpr.Next);
        node->AnExpr.Expr->Expr.Parent = node->AnExpr.Parent;
        PrepareCodeInOrder(node->AnExpr.Expr);
        break;

    case kProcess:
        node->Process.SpecList->SpecList.Parent = node->Process.Parent;
        node->Process.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->Process.SpecList);
        node->Process.SLC = (node->Process.SpecList->SpecList.DCL > 0);
        break;

    case kAssign:
        node->Assign.SpecList->SpecList.Parent = node->Assign.Parent;
        node->Assign.Rval->ExprList.Parent = node->Assign.Parent;
        PrepareCodeInOrder(node->Assign.Rval);
        node->Assign.Lval->ExprList.Parent = node->Assign.Parent;
        PrepareCodeInOrder(node->Assign.Lval);
        node->Assign.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->Assign.SpecList);
        node->Assign.SLC = (node->Assign.SpecList->SpecList.DCL > 0);
        break;

    case kAltType:
        node->AltType.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->AltType.SpecList->SpecList.Parent = node->AltType.Parent;
        PrepareCodeInOrder(node->AltType.SpecList);
        node->AltType.ARC = 0;
        node->AltType.SLC = (node->AltType.SpecList->SpecList.DCL > 0);
        break;

    case kAlt:
        node->Alt.AltList->AltList.Parent = node->Alt.Parent;
        PrepareCodeInOrder(node->Alt.AltList);
        node->Alt.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->Alt.SpecList->SpecList.Parent = node->Alt.Parent;
        PrepareCodeInOrder(node->Alt.SpecList);
        node->Alt.ARC = node->Alt.AltList->AltList.ARC;
        node->Alt.SpecList->SpecList.DCL += (node->Alt.TLA ? node->Alt.ARC : 0);
        node->Alt.SLC = (node->Alt.SpecList->SpecList.DCL > 0) + node->Alt.AltList->AltList.SLC;
        break;

    case kAltRep:
        node->AltRep.AltList->AltList.Parent = node->AltRep.Parent;
        PrepareCodeInOrder(node->AltRep.AltList);
        node->AltRep.Replicator->Replicator.AtomicSpec = false;
        node->AltRep.Replicator->Replicator.Parent = node->AltRep.Parent;
        PrepareCodeInOrder(node->AltRep.Replicator);
        node->AltRep.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->AltRep.SpecList->SpecList.Parent = node->AltRep.Parent;
        PrepareCodeInOrder(node->AltRep.SpecList);
        node->AltRep.ARC =
            CountAltRepDecls(node->AltRep.Replicator) + node->AltRep.AltList->AltList.ARC;
        node->AltRep.SpecList->SpecList.DCL += (node->AltRep.TLA ? node->AltRep.ARC : 0);
        node->AltRep.SLC =
            (node->AltRep.SpecList->SpecList.DCL > 0) + node->AltRep.AltList->AltList.SLC;
        break;

    case kParType:
        node->ParType.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->ParType.SpecList->SpecList.Parent = node->ParType.Parent;
        PrepareCodeInOrder(node->ParType.SpecList);
        node->ParType.SLC = (node->ParType.SpecList->SpecList.DCL > 0);
        break;

    case kPar:
        node->Par.ProcList->ProcList.Parent = node->Par.Parent;
        PrepareCodeInOrder(node->Par.ProcList);
        node->Par.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->Par.SpecList->SpecList.Parent = node->Par.Parent;
        PrepareCodeInOrder(node->Par.SpecList);
        node->Par.SLC = (node->Par.SpecList->SpecList.DCL > 0) + node->Par.ProcList->ProcList.SLC;
        break;

    case kParRep:
        node->ParRep.Process->Process.Parent = node->ParRep.Parent;
        node->ParRep.Process->Process.TLA = Tree_IsType(node->ParRep.Process, kAltType);
        PrepareCodeInOrder(node->ParRep.Process);
        node->ParRep.Replicator->Replicator.AtomicSpec = true;
        node->ParRep.Replicator->Replicator.Parent = node->ParRep.Parent;
        PrepareCodeInOrder(node->ParRep.Replicator);
        node->ParRep.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->ParRep.SpecList->SpecList.Parent = node->ParRep.Parent;
        PrepareCodeInOrder(node->ParRep.SpecList);
        node->ParRep.SpecList->SpecList.DCL += CountRepDecls(node->ParRep.Replicator);
        node->ParRep.SLC =
            (node->ParRep.SpecList->SpecList.DCL > 0) + node->ParRep.Process->Process.SLC;
        break;

    case kProcessor:
        node->Processor.Process->Process.Parent = node->Processor.Parent;
        node->Processor.Process->Process.TLA = node->Processor.TLA;
        PrepareCodeInOrder(node->Processor.Process);
        node->Processor.Expr->Expr.Parent = node->Processor.Parent;
        PrepareCodeInOrder(node->Processor.Expr);
        node->Processor.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->Processor.SpecList->SpecList.Parent = node->Processor.Parent;
        PrepareCodeInOrder(node->Processor.SpecList);
        node->Processor.SLC = (node->Processor.SpecList->SpecList.DCL > 0);
        break;

    case kIfType:
        node->IfType.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->IfType.SpecList->SpecList.Parent = node->IfType.Parent;
        PrepareCodeInOrder(node->IfType.SpecList);
        node->IfType.SLC = (node->IfType.SpecList->SpecList.DCL > 0);
        break;

    case kIf:
        node->If.ChoiceList->ChoiceList.Parent = node->If.Parent;
        PrepareCodeInOrder(node->If.ChoiceList);
        node->If.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->If.SpecList->SpecList.Parent = node->If.Parent;
        PrepareCodeInOrder(node->If.SpecList);
        node->If.SLC = (node->If.SpecList->SpecList.DCL > 0) + node->If.ChoiceList->ChoiceList.SLC;
        break;

    case kIfRep:
        node->IfRep.ChoiceList->ChoiceList.Parent = node->IfRep.Parent;
        PrepareCodeInOrder(node->IfRep.ChoiceList);
        node->IfRep.Replicator->Replicator.AtomicSpec = IsAtomic(node);
        node->IfRep.Replicator->Replicator.Parent = node->IfRep.Parent;
        PrepareCodeInOrder(node->IfRep.Replicator);
        node->IfRep.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->IfRep.SpecList->SpecList.Parent = node->IfRep.Parent;
        PrepareCodeInOrder(node->IfRep.SpecList);
        node->IfRep.SpecList->SpecList.DCL += CountRepDecls(node->IfRep.Replicator);
        node->IfRep.SLC =
            (node->IfRep.SpecList->SpecList.DCL > 0) + node->IfRep.ChoiceList->ChoiceList.SLC;
        break;

    case kInput:
        node->Input.SpecList->SpecList.Parent = node->Input.Parent;
        node->Input.ExprList->ExprList.Parent = node->Input.Parent;
        PrepareCodeInOrder(node->Input.ExprList);
        node->Input.Element->Element.Parent = node->Input.Parent;
        PrepareCodeInOrder(node->Input.Element);
        node->Input.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->Input.SpecList);
        node->Input.SLC = (node->Input.SpecList->SpecList.DCL > 0);
        break;

    case kOutput:
        node->Output.SpecList->SpecList.Parent = node->Output.Parent;
        node->Output.ExprList->ExprList.Parent = node->Output.Parent;
        PrepareCodeInOrder(node->Output.ExprList);
        node->Output.Element->Element.Parent = node->Output.Parent;
        PrepareCodeInOrder(node->Output.Element);
        node->Output.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->Output.SpecList);
        node->Output.SLC = (node->Output.SpecList->SpecList.DCL > 0);
        break;

    case kCaseIn:
        node->CaseIn.SpecList->SpecList.Parent = node->CaseIn.Parent;
        node->CaseIn.CaseList->CaseList.Parent = node->CaseIn.Parent;
        PrepareCodeInOrder(node->CaseIn.CaseList);
        node->CaseIn.Element->Element.Parent = node->CaseIn.Parent;
        PrepareCodeInOrder(node->CaseIn.Element);
        node->CaseIn.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->CaseIn.SpecList);
        node->CaseIn.SLC =
            (node->CaseIn.SpecList->SpecList.DCL > 0) + node->CaseIn.CaseList->CaseList.SLC;
        break;

    case kAfter:
        node->After.SpecList->SpecList.Parent = node->After.Parent;
        node->After.Expr->Expr.Parent = node->After.Parent;
        PrepareCodeInOrder(node->After.Expr);
        node->After.Element->Element.Parent = node->After.Parent;
        PrepareCodeInOrder(node->After.Element);
        node->After.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->After.SpecList);
        node->After.SLC = (node->After.SpecList->SpecList.DCL > 0);
        break;

    case kSeqRep:
        node->SeqRep.SpecList->SpecList.Parent = node->SeqRep.Parent;
        node->SeqRep.Process->Process.Parent = node->SeqRep.Parent;
        node->SeqRep.Process->Process.TLA = Tree_IsType(node->SeqRep.Process, kAltType);
        PrepareCodeInOrder(node->SeqRep.Process);
        node->SeqRep.Replicator->Replicator.AtomicSpec = IsAtomic(node->SeqRep.Process);
        node->SeqRep.Replicator->Replicator.Parent = node->SeqRep.Parent;
        PrepareCodeInOrder(node->SeqRep.Replicator);
        node->SeqRep.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->SeqRep.SpecList);
        node->SeqRep.SpecList->SpecList.DCL += CountRepDecls(node->SeqRep.Replicator);
        node->SeqRep.SLC =
            (node->SeqRep.SpecList->SpecList.DCL > 0) + node->SeqRep.Process->Process.SLC;
        break;

    case kSeq:
        node->Seq.SpecList->SpecList.Parent = node->Seq.Parent;
        node->Seq.ProcList->ProcList.Parent = node->Seq.Parent;
        PrepareCodeInOrder(node->Seq.ProcList);
        node->Seq.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->Seq.SpecList);
        node->Seq.SLC = (node->Seq.SpecList->SpecList.DCL > 0) + node->Seq.ProcList->ProcList.SLC;
        break;

    case kCase:
        node->Case.SpecList->SpecList.Parent = node->Case.Parent;
        node->Case.ChoiceList->ChoiceList.Parent = node->Case.Parent;
        PrepareCodeInOrder(node->Case.ChoiceList);
        node->Case.Selector->Expr.Parent = node->Case.Parent;
        PrepareCodeInOrder(node->Case.Selector);
        node->Case.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->Case.SpecList);
        node->Case.SLC =
            (node->Case.SpecList->SpecList.DCL > 0) + node->Case.ChoiceList->ChoiceList.SLC;
        break;

    case kWhile:
        node->While.SpecList->SpecList.Parent = node->While.Parent;
        node->While.Process->Process.Parent = node->While.Parent;
        node->While.Process->Process.TLA = Tree_IsType(node->While.Process, kAltType);
        PrepareCodeInOrder(node->While.Process);
        node->While.Expr->Expr.Parent = node->While.Parent;
        PrepareCodeInOrder(node->While.Expr);
        node->While.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->While.SpecList);
        node->While.SLC =
            (node->While.SpecList->SpecList.DCL > 0) + node->While.Process->Process.SLC;
        break;

    case kSkip:
        node->Skip.SpecList->SpecList.Parent = node->Skip.Parent;
        node->Skip.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->Skip.SpecList);
        node->Skip.SLC = (node->Skip.SpecList->SpecList.DCL > 0);
        break;

    case kStop:
        node->Stop.SpecList->SpecList.Parent = node->Stop.Parent;
        node->Stop.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->Stop.SpecList);
        node->Stop.SLC = (node->Stop.SpecList->SpecList.DCL > 0);
        break;

    case kInstance:
        AddVUsage(node->Instance.Sym, xxAccess);
        ;
        node->Instance.ExprList->ExprList.Parent = node->Instance.Parent;
        PrepareCodeInOrder(node->Instance.ExprList);
        node->Instance.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->Instance.SpecList->SpecList.Parent = node->Instance.Parent;
        PrepareCodeInOrder(node->Instance.SpecList);
        node->Instance.SLC = (node->Instance.SpecList->SpecList.DCL > 0);
        break;

    case kCCode:
        MarkCCodeUsage(node->CCode.Code, node->CCode.Pos, node->CCode.Scope);
        ;
        node->CCode.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->CCode.SpecList->SpecList.Parent = node->CCode.Parent;
        PrepareCodeInOrder(node->CCode.SpecList);
        node->CCode.SLC = (node->CCode.SpecList->SpecList.DCL > 0);
        break;

    case kNullProcess:
        node->NullProcess.SpecList->SpecList.Parent = node->NullProcess.Parent;
        node->NullProcess.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->NullProcess.SpecList);
        node->NullProcess.SLC = (node->NullProcess.SpecList->SpecList.DCL > 0);
        break;

    case kAltList:
        node->AltList.ARC = 0;
        node->AltList.SLC = 0;
        break;

    case kNoAlt:
        node->NoAlt.ARC = 0;
        node->NoAlt.SLC = 0;
        break;

    case kAnAlts:
        node->AnAlts.SpecList->SpecList.Parent = node->AnAlts.Parent;
        node->AnAlts.Next->AltList.Parent = node->AnAlts.Parent;
        PrepareCodeInOrder(node->AnAlts.Next);
        node->AnAlts.SpecList->SpecList.AtomicSpec = false;
        PrepareCodeInOrder(node->AnAlts.SpecList);
        node->AnAlts.ARC = 0;
        node->AnAlts.SLC = 0;
        break;

    case kAnAlt:
        node->AnAlt.Guard->Guard.Parent = node->AnAlt.Parent;
        PrepareCodeInOrder(node->AnAlt.Guard);
        node->AnAlt.Next->AltList.Parent = node->AnAlt.Parent;
        PrepareCodeInOrder(node->AnAlt.Next);
        node->AnAlt.SpecList->SpecList.AtomicSpec = false;
        node->AnAlt.SpecList->SpecList.Parent = node->AnAlt.Parent;
        PrepareCodeInOrder(node->AnAlt.SpecList);
        node->AnAlt.ARC = node->AnAlt.Next->AltList.ARC;
        node->AnAlt.SLC = node->AnAlt.Next->AltList.SLC + (node->AnAlt.SpecList->SpecList.DCL > 0 ||
                                                           node->AnAlt.Guard->Guard.SLC > 0);
        break;

    case kANewAlt:
        node->ANewAlt.SpecList->SpecList.Parent = node->ANewAlt.Parent;
        node->ANewAlt.AltType->AltType.Parent = node->ANewAlt.Parent;
        node->ANewAlt.AltType->AltType.TLA = false;
        PrepareCodeInOrder(node->ANewAlt.AltType);
        node->ANewAlt.Next->AltList.Parent = node->ANewAlt.Parent;
        PrepareCodeInOrder(node->ANewAlt.Next);
        node->ANewAlt.SpecList->SpecList.AtomicSpec = false;
        PrepareCodeInOrder(node->ANewAlt.SpecList);
        node->ANewAlt.ARC = node->ANewAlt.Next->AltList.ARC + node->ANewAlt.AltType->AltType.ARC;
        node->ANewAlt.SLC =
            node->ANewAlt.Next->AltList.SLC +
            (node->ANewAlt.SpecList->SpecList.DCL > 0 || node->ANewAlt.AltType->AltType.SLC > 0);
        break;

    case kGuard:
        node->Guard.Expr->Expr.Parent = node->Guard.Parent;
        PrepareCodeInOrder(node->Guard.Expr);
        node->Guard.SLC = 0;
        break;

    case kAltInput:
        node->AltInput.Process->Process.Parent = node->AltInput.Parent;
        node->AltInput.Process->Process.TLA = Tree_IsType(node->AltInput.Process, kAltType);
        PrepareCodeInOrder(node->AltInput.Process);
        node->AltInput.Input->Input.Parent = node->AltInput.Parent;
        node->AltInput.Input->Input.TLA = false;
        PrepareCodeInOrder(node->AltInput.Input);
        node->AltInput.Expr->Expr.Parent = node->AltInput.Parent;
        PrepareCodeInOrder(node->AltInput.Expr);
        node->AltInput.SLC = node->AltInput.Input->Input.SLC + node->AltInput.Process->Process.SLC;
        break;

    case kAltTimer:
        node->AltTimer.Process->Process.Parent = node->AltTimer.Parent;
        node->AltTimer.Process->Process.TLA = Tree_IsType(node->AltTimer.Process, kAltType);
        PrepareCodeInOrder(node->AltTimer.Process);
        node->AltTimer.After->After.Parent = node->AltTimer.Parent;
        node->AltTimer.After->After.TLA = false;
        PrepareCodeInOrder(node->AltTimer.After);
        node->AltTimer.Expr->Expr.Parent = node->AltTimer.Parent;
        PrepareCodeInOrder(node->AltTimer.Expr);
        node->AltTimer.SLC = node->AltTimer.After->After.SLC + node->AltTimer.Process->Process.SLC;
        break;

    case kAltCaseIn:
        node->AltCaseIn.CaseIn->CaseIn.Parent = node->AltCaseIn.Parent;
        node->AltCaseIn.CaseIn->CaseIn.TLA = false;
        PrepareCodeInOrder(node->AltCaseIn.CaseIn);
        node->AltCaseIn.Expr->Expr.Parent = node->AltCaseIn.Parent;
        PrepareCodeInOrder(node->AltCaseIn.Expr);
        node->AltCaseIn.SLC = node->AltCaseIn.CaseIn->CaseIn.SLC;
        break;

    case kNoInput:
        node->NoInput.Process->Process.Parent = node->NoInput.Parent;
        node->NoInput.Process->Process.TLA = Tree_IsType(node->NoInput.Process, kAltType);
        PrepareCodeInOrder(node->NoInput.Process);
        node->NoInput.Expr->Expr.Parent = node->NoInput.Parent;
        PrepareCodeInOrder(node->NoInput.Expr);
        node->NoInput.SLC = node->NoInput.Process->Process.SLC;
        break;

    case kChoiceList:
        node->ChoiceList.SLC = 0;
        break;

    case kNoChoice:
        node->NoChoice.SLC = 0;
        break;

    case kAChoices:
        node->AChoices.SpecList->SpecList.Parent = node->AChoices.Parent;
        node->AChoices.Next->ChoiceList.Parent = node->AChoices.Parent;
        PrepareCodeInOrder(node->AChoices.Next);
        node->AChoices.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->AChoices.SpecList);
        node->AChoices.SLC = 0;
        break;

    case kAChoice:
        node->AChoice.Process->Process.Parent = node->AChoice.Parent;
        node->AChoice.Process->Process.TLA = Tree_IsType(node->AChoice.Process, kAltType);
        PrepareCodeInOrder(node->AChoice.Process);
        node->AChoice.ExprList->ExprList.Parent = node->AChoice.Parent;
        PrepareCodeInOrder(node->AChoice.ExprList);
        node->AChoice.Next->ChoiceList.Parent = node->AChoice.Parent;
        PrepareCodeInOrder(node->AChoice.Next);
        node->AChoice.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        node->AChoice.SpecList->SpecList.Parent = node->AChoice.Parent;
        PrepareCodeInOrder(node->AChoice.SpecList);
        node->AChoice.SLC =
            node->AChoice.Next->ChoiceList.SLC +
            (node->AChoice.SpecList->SpecList.DCL > 0 || node->AChoice.Process->Process.SLC > 0);
        break;

    case kANewIf:
        node->ANewIf.SpecList->SpecList.Parent = node->ANewIf.Parent;
        node->ANewIf.IfType->IfType.Parent = node->ANewIf.Parent;
        node->ANewIf.IfType->IfType.TLA = false;
        PrepareCodeInOrder(node->ANewIf.IfType);
        node->ANewIf.Next->ChoiceList.Parent = node->ANewIf.Parent;
        PrepareCodeInOrder(node->ANewIf.Next);
        node->ANewIf.SpecList->SpecList.AtomicSpec = IsAtomic(node);
        PrepareCodeInOrder(node->ANewIf.SpecList);
        node->ANewIf.SLC =
            node->ANewIf.Next->ChoiceList.SLC +
            (node->ANewIf.SpecList->SpecList.DCL > 0 || node->ANewIf.IfType->IfType.SLC > 0);
        break;

    case kProcList:
        node->ProcList.SLC = 0;
        break;

    case kNoProcess:
        node->NoProcess.SLC = 0;
        break;

    case kAProcess:
        node->AProcess.Process->Process.Parent = node->AProcess.Parent;
        node->AProcess.Process->Process.TLA = Tree_IsType(node->AProcess.Process, kAltType);
        PrepareCodeInOrder(node->AProcess.Process);
        node->AProcess.Next->ProcList.Parent = node->AProcess.Parent;
        PrepareCodeInOrder(node->AProcess.Next);
        node->AProcess.SLC =
            node->AProcess.Next->ProcList.SLC + (node->AProcess.Process->Process.SLC > 0);
        break;

    case kCaseList:
        node->CaseList.SLC = 0;
        break;

    case kNoCase:
        node->NoCase.SLC = 0;
        break;

    case kACase:
        node->ACase.Process->Process.Parent = node->ACase.Parent;
        node->ACase.Process->Process.TLA = Tree_IsType(node->ACase.Process, kAltType);
        PrepareCodeInOrder(node->ACase.Process);
        node->ACase.ExprList->ExprList.Parent = node->ACase.Parent;
        PrepareCodeInOrder(node->ACase.ExprList);
        node->ACase.SpecList->SpecList.AtomicSpec = false;
        node->ACase.SpecList->SpecList.Parent = node->ACase.Parent;
        PrepareCodeInOrder(node->ACase.SpecList);
        node->ACase.Next->CaseList.Parent = node->ACase.Parent;
        PrepareCodeInOrder(node->ACase.Next);
        node->ACase.SLC =
            node->ACase.Next->CaseList.SLC +
            (node->ACase.SpecList->SpecList.DCL > 0 || node->ACase.Process->Process.SLC > 0);
        break;
    default:
        break;
    }
}
