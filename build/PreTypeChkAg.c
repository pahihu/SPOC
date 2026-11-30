/* Assign inherited types before semantic checking. */

#include "PreTypeChkAg.h"

static void AssignInheritedTypes(tTree node);

void PreTypeChkAg(tTree node)
{
    AssignInheritedTypes(node);
}

static void AssignInheritedTypes(tTree node)
{
    switch (node->Kind) {    case kStart:
        node->Start.Process->Process.V1In = 0;
        AssignInheritedTypes(node->Start.Process);
        break;

    case kSpecList:
        node->SpecList.V1Out = node->SpecList.V1In;
        break;

    case kNoSpec:
        node->NoSpec.V1Out = node->NoSpec.V1In;
        break;

    case kASpec:
        node->ASpec.Spec->Spec.V1In = node->ASpec.V1In;
        AssignInheritedTypes(node->ASpec.Spec);
        node->ASpec.Next->SpecList.V1In = node->ASpec.Spec->Spec.V1Out;
        AssignInheritedTypes(node->ASpec.Next);
        node->ASpec.V1Out = node->ASpec.Next->SpecList.V1Out;
        break;

    case kSpec:
        node->Spec.V1Out = node->Spec.V1In;
        break;

    case kDeclType:
        node->DeclType.Type->Type.V1In = node->DeclType.V1In;
        AssignInheritedTypes(node->DeclType.Type);
        node->DeclType.V1Out = node->DeclType.Type->Type.V1Out;
        break;

    case kDecl:
        AssignInheritedTypes(node->Decl.IdList);
        node->Decl.Type->Type.V1In = node->Decl.V1In;
        AssignInheritedTypes(node->Decl.Type);
        node->Decl.V1Out = node->Decl.Type->Type.V1Out;
        break;

    case kIs:
        node->Is.Type->Type.V1In = node->Is.V1In;
        AssignInheritedTypes(node->Is.Type);
        node->Is.Elemental->Elemental.V1In = node->Is.Type->Type.V1Out;
        node->Is.Elemental->Elemental.FLIn = NoTree;
        AssignInheritedTypes(node->Is.Elemental);
        if (!((SymbolType(node->Is.Sym) != NoTree))) {
            SymbolType(node->Is.Sym) = node->Is.Elemental->Elemental.DefType;
        }
        node->Is.V1Out = node->Is.Elemental->Elemental.V1Out;
        break;

    case kAVal:
        node->AVal.Type->Type.V1In = node->AVal.V1In;
        AssignInheritedTypes(node->AVal.Type);
        node->AVal.Expr->Expr.V1In = node->AVal.Type->Type.V1Out;
        node->AVal.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->AVal.Expr);
        if (!((SymbolType(node->AVal.Sym) != NoTree))) {
            SymbolType(node->AVal.Sym) = node->AVal.Expr->Expr.DefType;
        }
        node->AVal.V1Out = node->AVal.Expr->Expr.V1Out;
        break;

    case kVal:
        node->Val.Type->Type.V1In = node->Val.V1In;
        AssignInheritedTypes(node->Val.Type);
        node->Val.Expr->Expr.V1In = node->Val.Type->Type.V1Out;
        node->Val.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->Val.Expr);
        if (!((SymbolType(node->Val.Sym) != NoTree))) {
            SymbolType(node->Val.Sym) = node->Val.Expr->Expr.DefType;
        }
        node->Val.V1Out = node->Val.Expr->Expr.V1Out;
        break;

    case kValRetypes:
        node->ValRetypes.Type->Type.V1In = node->ValRetypes.V1In;
        AssignInheritedTypes(node->ValRetypes.Type);
        node->ValRetypes.Expr->Expr.V1In = node->ValRetypes.Type->Type.V1Out;
        node->ValRetypes.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->ValRetypes.Expr);
        if (!((SymbolType(node->ValRetypes.Sym) != NoTree))) {
            SymbolType(node->ValRetypes.Sym) = node->ValRetypes.Expr->Expr.DefType;
        }
        node->ValRetypes.V1Out = node->ValRetypes.Expr->Expr.V1Out;
        break;

    case kValReshapes:
        node->ValReshapes.Type->Type.V1In = node->ValReshapes.V1In;
        AssignInheritedTypes(node->ValReshapes.Type);
        node->ValReshapes.Expr->Expr.V1In = node->ValReshapes.Type->Type.V1Out;
        node->ValReshapes.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->ValReshapes.Expr);
        if (!((SymbolType(node->ValReshapes.Sym) != NoTree))) {
            SymbolType(node->ValReshapes.Sym) = node->ValReshapes.Expr->Expr.DefType;
        }
        node->ValReshapes.V1Out = node->ValReshapes.Expr->Expr.V1Out;
        break;

    case kRetypes:
        node->Retypes.Type->Type.V1In = node->Retypes.V1In;
        AssignInheritedTypes(node->Retypes.Type);
        node->Retypes.Elemental->Elemental.V1In = node->Retypes.Type->Type.V1Out;
        node->Retypes.Elemental->Elemental.FLIn = NoTree;
        AssignInheritedTypes(node->Retypes.Elemental);
        node->Retypes.V1Out = node->Retypes.Elemental->Elemental.V1Out;
        break;

    case kReshapes:
        node->Reshapes.Type->Type.V1In = node->Reshapes.V1In;
        AssignInheritedTypes(node->Reshapes.Type);
        node->Reshapes.Elemental->Elemental.V1In = node->Reshapes.Type->Type.V1Out;
        node->Reshapes.Elemental->Elemental.FLIn = NoTree;
        AssignInheritedTypes(node->Reshapes.Elemental);
        node->Reshapes.V1Out = node->Reshapes.Elemental->Elemental.V1Out;
        break;

    case kDefAPro:
        node->DefAPro.V1Out = node->DefAPro.V1In;
        break;

    case kDefSeqPro:
        AssignInheritedTypes(node->DefSeqPro.SeqProList);
        node->DefSeqPro.V1Out = node->DefSeqPro.V1In;
        break;

    case kDefTagPro:
        AssignInheritedTypes(node->DefTagPro.TagProList);
        node->DefTagPro.V1Out = node->DefTagPro.V1In;
        break;

    case kDefAProc:
        node->DefAProc.Formals->Formals.V1In = node->DefAProc.V1In;
        AssignInheritedTypes(node->DefAProc.Formals);
        node->DefAProc.V1Out = node->DefAProc.Formals->Formals.V1Out;
        break;

    case kDefProc:
        node->DefProc.Formals->Formals.V1In = node->DefProc.V1In;
        AssignInheritedTypes(node->DefProc.Formals);
        node->DefProc.Process->Process.V1In = node->DefProc.Formals->Formals.V1Out;
        AssignInheritedTypes(node->DefProc.Process);
        node->DefProc.V1Out = node->DefProc.Process->Process.V1Out;
        break;

    case kInlineDefProc:
        node->InlineDefProc.Formals->Formals.V1In = node->InlineDefProc.V1In;
        AssignInheritedTypes(node->InlineDefProc.Formals);
        node->InlineDefProc.Process->Process.V1In = node->InlineDefProc.Formals->Formals.V1Out;
        AssignInheritedTypes(node->InlineDefProc.Process);
        node->InlineDefProc.V1Out = node->InlineDefProc.Process->Process.V1Out;
        break;

    case kPrototypeProc:
        node->PrototypeProc.Formals->Formals.V1In = node->PrototypeProc.V1In;
        AssignInheritedTypes(node->PrototypeProc.Formals);
        node->PrototypeProc.V1Out = node->PrototypeProc.Formals->Formals.V1Out;
        break;

    case kDefAFunc:
        node->DefAFunc.TypeList->TypeList.V1In = node->DefAFunc.V1In;
        AssignInheritedTypes(node->DefAFunc.TypeList);
        node->DefAFunc.Formals->Formals.V1In = node->DefAFunc.TypeList->TypeList.V1Out;
        AssignInheritedTypes(node->DefAFunc.Formals);
        node->DefAFunc.V1Out = node->DefAFunc.Formals->Formals.V1Out;
        break;

    case kDefFunc:
        node->DefFunc.TypeList->TypeList.V1In = node->DefFunc.V1In;
        AssignInheritedTypes(node->DefFunc.TypeList);
        node->DefFunc.Formals->Formals.V1In = node->DefFunc.TypeList->TypeList.V1Out;
        AssignInheritedTypes(node->DefFunc.Formals);
        node->DefFunc.Valof->Valof.V1In = node->DefFunc.Formals->Formals.V1Out;
        node->DefFunc.Valof->Valof.FLIn = NoTree;
        AssignInheritedTypes(node->DefFunc.Valof);
        node->DefFunc.V1Out = node->DefFunc.Valof->Valof.V1Out;
        break;

    case kInlineDefFunc:
        node->InlineDefFunc.TypeList->TypeList.V1In = node->InlineDefFunc.V1In;
        AssignInheritedTypes(node->InlineDefFunc.TypeList);
        node->InlineDefFunc.Formals->Formals.V1In = node->InlineDefFunc.TypeList->TypeList.V1Out;
        AssignInheritedTypes(node->InlineDefFunc.Formals);
        node->InlineDefFunc.Valof->Valof.V1In = node->InlineDefFunc.Formals->Formals.V1Out;
        node->InlineDefFunc.Valof->Valof.FLIn = NoTree;
        AssignInheritedTypes(node->InlineDefFunc.Valof);
        node->InlineDefFunc.V1Out = node->InlineDefFunc.Valof->Valof.V1Out;
        break;

    case kDefIsFunc:
        node->DefIsFunc.TypeList->TypeList.V1In = node->DefIsFunc.V1In;
        AssignInheritedTypes(node->DefIsFunc.TypeList);
        node->DefIsFunc.Formals->Formals.V1In = node->DefIsFunc.TypeList->TypeList.V1Out;
        AssignInheritedTypes(node->DefIsFunc.Formals);
        node->DefIsFunc.ExprList->ExprList.V1In = node->DefIsFunc.Formals->Formals.V1Out;
        node->DefIsFunc.ExprList->ExprList.FLIn = NoTree;
        AssignInheritedTypes(node->DefIsFunc.ExprList);
        node->DefIsFunc.V1Out = node->DefIsFunc.ExprList->ExprList.V1Out;
        break;

    case kInlineDefIsFunc:
        node->InlineDefIsFunc.TypeList->TypeList.V1In = node->InlineDefIsFunc.V1In;
        AssignInheritedTypes(node->InlineDefIsFunc.TypeList);
        node->InlineDefIsFunc.Formals->Formals.V1In =
            node->InlineDefIsFunc.TypeList->TypeList.V1Out;
        AssignInheritedTypes(node->InlineDefIsFunc.Formals);
        node->InlineDefIsFunc.ExprList->ExprList.V1In =
            node->InlineDefIsFunc.Formals->Formals.V1Out;
        node->InlineDefIsFunc.ExprList->ExprList.FLIn = NoTree;
        AssignInheritedTypes(node->InlineDefIsFunc.ExprList);
        node->InlineDefIsFunc.V1Out = node->InlineDefIsFunc.ExprList->ExprList.V1Out;
        break;

    case kPrototypeFunc:
        node->PrototypeFunc.TypeList->TypeList.V1In = node->PrototypeFunc.V1In;
        AssignInheritedTypes(node->PrototypeFunc.TypeList);
        node->PrototypeFunc.Formals->Formals.V1In = node->PrototypeFunc.TypeList->TypeList.V1Out;
        AssignInheritedTypes(node->PrototypeFunc.Formals);
        node->PrototypeFunc.V1Out = node->PrototypeFunc.Formals->Formals.V1Out;
        break;

    case kNullSpec:
        node->NullSpec.V1Out = node->NullSpec.V1In;
        break;

    case kHCode:
        node->HCode.V1Out = node->HCode.V1In;
        break;

    case kCallFrame:
        node->CallFrame.V1Out = node->CallFrame.V1In;
        break;

    case kParFrame:
        node->ParFrame.V1Out = node->ParFrame.V1In;
        break;

    case kFormals:
        node->Formals.V1Out = node->Formals.V1In;
        break;

    case kNoFormal:
        node->NoFormal.V1Out = node->NoFormal.V1In;
        break;

    case kNoFormals:
        node->NoFormals.V1Out = node->NoFormals.V1In;
        break;

    case kAFormal:
        node->AFormal.Next->Formals.V1In = node->AFormal.V1In;
        AssignInheritedTypes(node->AFormal.Next);
        node->AFormal.Type->Type.V1In = node->AFormal.Next->Formals.V1Out;
        AssignInheritedTypes(node->AFormal.Type);
        node->AFormal.V1Out = node->AFormal.Type->Type.V1Out;
        AssignInheritedTypes(node->AFormal.By);
        break;

    case kReplicator:
        node->Replicator.From->Expr.V1In = node->Replicator.V1In;
        node->Replicator.From->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->Replicator.From);
        node->Replicator.For->Expr.V1In = node->Replicator.From->Expr.V1Out;
        node->Replicator.For->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->Replicator.For);
        node->Replicator.V1Out = node->Replicator.For->Expr.V1Out;
        break;

    case kATagPro:
        AssignInheritedTypes(node->ATagPro.SeqProList);
        AssignInheritedTypes(node->ATagPro.Next);
        break;

    case kAnId:
        AssignInheritedTypes(node->AnId.Next);
        break;

    case kType:
        node->Type.V1Out = node->Type.V1In;
        break;

    case kArray:
        node->Array.Expr->Expr.V1In = node->Array.V1In;
        node->Array.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->Array.Expr);
        node->Array.Type->Type.V1In = node->Array.Expr->Expr.V1Out;
        AssignInheritedTypes(node->Array.Type);
        node->Array.V1Out = node->Array.Type->Type.V1Out;
        break;

    case kUserArray:
        node->UserArray.Expr->Expr.V1In = node->UserArray.V1In;
        node->UserArray.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->UserArray.Expr);
        node->UserArray.Type->Type.V1In = node->UserArray.Expr->Expr.V1Out;
        AssignInheritedTypes(node->UserArray.Type);
        node->UserArray.V1Out = node->UserArray.Type->Type.V1Out;
        break;

    case kChan:
        node->Chan.V1Out = node->Chan.V1In;
        AssignInheritedTypes(node->Chan.Protocol);
        break;

    case kTimer:
        node->Timer.V1Out = node->Timer.V1In;
        break;

    case kUntyped:
        node->Untyped.V1Out = node->Untyped.V1In;
        break;

    case kUntypedByte:
        node->UntypedByte.V1Out = node->UntypedByte.V1In;
        break;

    case kUntypedReal:
        node->UntypedReal.V1Out = node->UntypedReal.V1In;
        break;

    case kUntypedInteger:
        node->UntypedInteger.V1Out = node->UntypedInteger.V1In;
        break;

    case kUntypedInt:
        node->UntypedInt.V1Out = node->UntypedInt.V1In;
        break;

    case kUntypedHex:
        node->UntypedHex.V1Out = node->UntypedHex.V1In;
        break;

    case kPrimitive:
        node->Primitive.V1Out = node->Primitive.V1In;
        break;

    case kNumeric:
        node->Numeric.V1Out = node->Numeric.V1In;
        break;

    case kInteger:
        node->Integer.V1Out = node->Integer.V1In;
        break;

    case kInt:
        node->Int.V1Out = node->Int.V1In;
        break;

    case kUserInt:
        node->UserInt.V1Out = node->UserInt.V1In;
        break;

    case kInt16:
        node->Int16.V1Out = node->Int16.V1In;
        break;

    case kUserInt16:
        node->UserInt16.V1Out = node->UserInt16.V1In;
        break;

    case kInt32:
        node->Int32.V1Out = node->Int32.V1In;
        break;

    case kUserInt32:
        node->UserInt32.V1Out = node->UserInt32.V1In;
        break;

    case kInt64:
        node->Int64.V1Out = node->Int64.V1In;
        break;

    case kUserInt64:
        node->UserInt64.V1Out = node->UserInt64.V1In;
        break;

    case kReal:
        node->Real.V1Out = node->Real.V1In;
        break;

    case kReal32:
        node->Real32.V1Out = node->Real32.V1In;
        break;

    case kUserReal32:
        node->UserReal32.V1Out = node->UserReal32.V1In;
        break;

    case kReal64:
        node->Real64.V1Out = node->Real64.V1In;
        break;

    case kUserReal64:
        node->UserReal64.V1Out = node->UserReal64.V1In;
        break;

    case kByte:
        node->Byte.V1Out = node->Byte.V1In;
        break;

    case kUserByte:
        node->UserByte.V1Out = node->UserByte.V1In;
        break;

    case kBool:
        node->Bool.V1Out = node->Bool.V1In;
        break;

    case kUserBool:
        node->UserBool.V1Out = node->UserBool.V1In;
        break;

    case kUserStructTypes:
        node->UserStructTypes.V1Out = node->UserStructTypes.V1In;
        AssignInheritedTypes(node->UserStructTypes.FieldList);
        break;

    case kUserDataTypes:
        node->UserDataTypes.V1Out = node->UserDataTypes.V1In;
        AssignInheritedTypes(node->UserDataTypes.FieldList);
        break;

    case kUserRecord:
        node->UserRecord.V1Out = node->UserRecord.V1In;
        AssignInheritedTypes(node->UserRecord.FieldList);
        break;

    case kUserPackedRecord:
        node->UserPackedRecord.V1Out = node->UserPackedRecord.V1In;
        AssignInheritedTypes(node->UserPackedRecord.FieldList);
        break;

    case kUserUnion:
        node->UserUnion.V1Out = node->UserUnion.V1In;
        AssignInheritedTypes(node->UserUnion.FieldList);
        break;

    case kUserChanRecord:
        node->UserChanRecord.V1Out = node->UserChanRecord.V1In;
        AssignInheritedTypes(node->UserChanRecord.FieldList);
        break;

    case kTypeList:
        node->TypeList.V1Out = node->TypeList.V1In;
        break;

    case kNoType:
        node->NoType.V1Out = node->NoType.V1In;
        break;

    case kAType:
        node->AType.Next->TypeList.V1In = node->AType.V1In;
        AssignInheritedTypes(node->AType.Next);
        node->AType.Type->Type.V1In = node->AType.Next->TypeList.V1Out;
        AssignInheritedTypes(node->AType.Type);
        node->AType.V1Out = node->AType.Type->Type.V1Out;
        break;

    case kAField:
        node->AField.Type->Type.V1In = 0;
        AssignInheritedTypes(node->AField.Type);
        AssignInheritedTypes(node->AField.Next);
        break;

    case kSimple:
        node->Simple.Type->Type.V1In = 0;
        AssignInheritedTypes(node->Simple.Type);
        break;

    case kCounted:
        node->Counted.Length->Type.V1In = 0;
        AssignInheritedTypes(node->Counted.Length);
        node->Counted.Type->Type.V1In = node->Counted.Length->Type.V1Out;
        AssignInheritedTypes(node->Counted.Type);
        break;

    case kASeqPro:
        AssignInheritedTypes(node->ASeqPro.Next);
        AssignInheritedTypes(node->ASeqPro.Protocol);
        break;

    case kExpr:
        node->Expr.V1Out = node->Expr.V1In;
        node->Expr.FLOut = node->Expr.FLIn;
        node->Expr.DefType = NoTree;
        break;

    case kBinary:
        AssignInheritedTypes(node->Binary.Op);
        node->Binary.Lop->Expr.V1In = node->Binary.V1In;
        node->Binary.Lop->Expr.FLIn = node->Binary.FLIn;
        AssignInheritedTypes(node->Binary.Lop);
        node->Binary.Rop->Expr.V1In = node->Binary.Lop->Expr.V1Out;
        node->Binary.Rop->Expr.FLIn = node->Binary.Lop->Expr.FLOut;
        AssignInheritedTypes(node->Binary.Rop);
        node->Binary.V1Out = node->Binary.Rop->Expr.V1Out;
        node->Binary.FLOut = node->Binary.Rop->Expr.FLOut;
        node->Binary.DefType = SynthDefType(node->Binary.Lop->Expr.DefType,
                                            node->Binary.Rop->Expr.DefType, node->Binary.Op);
        break;

    case kUnary:
        AssignInheritedTypes(node->Unary.Op);
        node->Unary.Expr->Expr.V1In = node->Unary.V1In;
        node->Unary.Expr->Expr.FLIn = node->Unary.FLIn;
        AssignInheritedTypes(node->Unary.Expr);
        node->Unary.V1Out = node->Unary.Expr->Expr.V1Out;
        node->Unary.FLOut = node->Unary.Expr->Expr.FLOut;
        node->Unary.DefType = NoTree;
        break;

    case kConst:
        node->Const.Type->Type.V1In = node->Const.V1In;
        AssignInheritedTypes(node->Const.Type);
        node->Const.V1Out = node->Const.Type->Type.V1Out;
        node->Const.FLOut = node->Const.FLIn;
        node->Const.DefType = node->Const.Type;
        break;

    case kValof:
        node->Valof.SpecList->SpecList.V1In = node->Valof.V1In;
        AssignInheritedTypes(node->Valof.SpecList);
        node->Valof.Process->Process.V1In = node->Valof.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->Valof.Process);
        node->Valof.ExprList->ExprList.V1In = node->Valof.Process->Process.V1Out;
        node->Valof.ExprList->ExprList.FLIn = node->Valof.FLIn;
        AssignInheritedTypes(node->Valof.ExprList);
        node->Valof.V1Out = node->Valof.ExprList->ExprList.V1Out;
        node->Valof.FLOut = node->Valof.ExprList->ExprList.FLOut;
        node->Valof.DefType = node->Valof.ExprList->ExprList.DefType;
        break;

    case kFuncCall:
        node->FuncCall.ExprList->ExprList.V1In = node->FuncCall.V1In;
        node->FuncCall.ExprList->ExprList.FLIn = node->FuncCall.FLIn;
        AssignInheritedTypes(node->FuncCall.ExprList);
        node->FuncCall.V1Out = node->FuncCall.ExprList->ExprList.V1Out;
        node->FuncCall.FLOut = node->FuncCall.ExprList->ExprList.FLOut;
        node->FuncCall.DefType = StripTypeList(SymbolType(node->FuncCall.Sym));
        break;

    case kElementalExpr:
        node->ElementalExpr.Elemental->Elemental.V1In = node->ElementalExpr.V1In;
        node->ElementalExpr.Elemental->Elemental.FLIn = node->ElementalExpr.FLIn;
        AssignInheritedTypes(node->ElementalExpr.Elemental);
        node->ElementalExpr.V1Out = node->ElementalExpr.Elemental->Elemental.V1Out;
        node->ElementalExpr.FLOut = node->ElementalExpr.Elemental->Elemental.FLOut;
        node->ElementalExpr.DefType = node->ElementalExpr.Elemental->Elemental.DefType;
        break;

    case kDefault:
        node->Default.V1Out = node->Default.V1In;
        node->Default.FLOut = node->Default.FLIn;
        node->Default.DefType = NoTree;
        break;

    case kConvert:
        node->Convert.Type->Type.V1In = node->Convert.V1In;
        AssignInheritedTypes(node->Convert.Type);
        node->Convert.Expr->Expr.V1In = node->Convert.Type->Type.V1Out;
        node->Convert.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->Convert.Expr);
        node->Convert.V1Out = node->Convert.Expr->Expr.V1Out;
        node->Convert.FLOut = node->Convert.Expr->Expr.FLOut;
        node->Convert.DefType = node->Convert.Type;
        break;

    case kRound:
        node->Round.Type->Type.V1In = node->Round.V1In;
        AssignInheritedTypes(node->Round.Type);
        node->Round.Expr->Expr.V1In = node->Round.Type->Type.V1Out;
        node->Round.Expr->Expr.FLIn = node->Round.FLIn;
        AssignInheritedTypes(node->Round.Expr);
        node->Round.V1Out = node->Round.Expr->Expr.V1Out;
        node->Round.FLOut = node->Round.Expr->Expr.FLOut;
        node->Round.DefType = node->Round.Type;
        break;

    case kTrunc:
        node->Trunc.Type->Type.V1In = node->Trunc.V1In;
        AssignInheritedTypes(node->Trunc.Type);
        node->Trunc.Expr->Expr.V1In = node->Trunc.Type->Type.V1Out;
        node->Trunc.Expr->Expr.FLIn = node->Trunc.FLIn;
        AssignInheritedTypes(node->Trunc.Expr);
        node->Trunc.V1Out = node->Trunc.Expr->Expr.V1Out;
        node->Trunc.FLOut = node->Trunc.Expr->Expr.FLOut;
        node->Trunc.DefType = node->Trunc.Type;
        break;

    case kMostPos:
        node->MostPos.Type->Type.V1In = node->MostPos.V1In;
        AssignInheritedTypes(node->MostPos.Type);
        node->MostPos.V1Out = node->MostPos.Type->Type.V1Out;
        node->MostPos.FLOut = node->MostPos.FLIn;
        node->MostPos.DefType = node->MostPos.Type;
        break;

    case kMostNeg:
        node->MostNeg.Type->Type.V1In = node->MostNeg.V1In;
        AssignInheritedTypes(node->MostNeg.Type);
        node->MostNeg.V1Out = node->MostNeg.Type->Type.V1Out;
        node->MostNeg.FLOut = node->MostNeg.FLIn;
        node->MostNeg.DefType = node->MostNeg.Type;
        break;

    case kCountArray:
        node->CountArray.Length->Expr.V1In = node->CountArray.V1In;
        node->CountArray.Length->Expr.FLIn = node->CountArray.FLIn;
        AssignInheritedTypes(node->CountArray.Length);
        node->CountArray.Expr->Expr.V1In = node->CountArray.Length->Expr.V1Out;
        node->CountArray.Expr->Expr.FLIn = node->CountArray.Length->Expr.FLOut;
        AssignInheritedTypes(node->CountArray.Expr);
        node->CountArray.V1Out = node->CountArray.Expr->Expr.V1Out;
        node->CountArray.FLOut = node->CountArray.Expr->Expr.FLOut;
        node->CountArray.DefType = NoTree;
        break;

    case kUnBound:
        node->UnBound.V1Out = node->UnBound.V1In;
        node->UnBound.FLOut = node->UnBound.FLIn;
        node->UnBound.DefType = NoTree;
        break;

    case kBytesIn:
        node->BytesIn.V1Out = node->BytesIn.V1In;
        node->BytesIn.FLOut = node->BytesIn.FLIn;
        node->BytesIn.DefType = mInt();
        break;

    case kBytesInType:
        node->BytesInType.Type->Type.V1In = node->BytesInType.V1In;
        AssignInheritedTypes(node->BytesInType.Type);
        node->BytesInType.V1Out = node->BytesInType.Type->Type.V1Out;
        node->BytesInType.FLOut = node->BytesInType.FLIn;
        node->BytesInType.DefType = mInt();
        break;

    case kBytesInExpr:
        node->BytesInExpr.Expr->Expr.V1In = node->BytesInExpr.V1In;
        node->BytesInExpr.Expr->Expr.FLIn = node->BytesInExpr.FLIn;
        AssignInheritedTypes(node->BytesInExpr.Expr);
        node->BytesInExpr.V1Out = node->BytesInExpr.Expr->Expr.V1Out;
        node->BytesInExpr.FLOut = node->BytesInExpr.Expr->Expr.FLOut;
        node->BytesInExpr.DefType = mInt();
        break;

    case kSizeOf:
        node->SizeOf.Type->Type.V1In = node->SizeOf.V1In;
        AssignInheritedTypes(node->SizeOf.Type);
        node->SizeOf.V1Out = node->SizeOf.Type->Type.V1Out;
        node->SizeOf.FLOut = node->SizeOf.FLIn;
        node->SizeOf.DefType = NoTree;
        break;

    case kOffsetOf:
        node->OffsetOf.Type->Type.V1In = node->OffsetOf.V1In;
        AssignInheritedTypes(node->OffsetOf.Type);
        node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.V1In =
            node->OffsetOf.Type->Type.V1Out;
        node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.FLIn =
            GetFieldList(node->OffsetOf.Type);
        AssignInheritedTypes(node->OffsetOf.UnmappedIdentifier);
        node->OffsetOf.V1Out = node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.V1Out;
        node->OffsetOf.FLOut = NoTree;
        node->OffsetOf.DefType = NoTree;
        break;

    case kStringElement:
        node->StringElement.V1Out = node->StringElement.V1In;
        node->StringElement.FLOut = node->StringElement.FLIn;
        node->StringElement.DefType = NoTree;
        break;

    case kString:
        node->String.Type->Type.V1In = node->String.V1In;
        AssignInheritedTypes(node->String.Type);
        node->String.V1Out = node->String.Type->Type.V1Out;
        node->String.FLOut = node->String.FLIn;
        node->String.DefType = NoTree;
        break;

    case kStringSubscript:
        node->StringSubscript.Next->StringElement.V1In = node->StringSubscript.V1In;
        node->StringSubscript.Next->StringElement.FLIn = node->StringSubscript.FLIn;
        AssignInheritedTypes(node->StringSubscript.Next);
        node->StringSubscript.Expr->Expr.V1In = node->StringSubscript.Next->StringElement.V1Out;
        node->StringSubscript.Expr->Expr.FLIn = node->StringSubscript.Next->StringElement.FLOut;
        AssignInheritedTypes(node->StringSubscript.Expr);
        node->StringSubscript.V1Out = node->StringSubscript.Expr->Expr.V1Out;
        node->StringSubscript.FLOut = node->StringSubscript.Expr->Expr.FLOut;
        node->StringSubscript.DefType = NoTree;
        break;

    case kStringRange:
        node->StringRange.Next->StringElement.V1In = node->StringRange.V1In;
        node->StringRange.Next->StringElement.FLIn = node->StringRange.FLIn;
        AssignInheritedTypes(node->StringRange.Next);
        node->StringRange.From->Expr.V1In = node->StringRange.Next->StringElement.V1Out;
        node->StringRange.From->Expr.FLIn = node->StringRange.Next->StringElement.FLOut;
        AssignInheritedTypes(node->StringRange.From);
        node->StringRange.For->Expr.V1In = node->StringRange.From->Expr.V1Out;
        node->StringRange.For->Expr.FLIn = node->StringRange.From->Expr.FLOut;
        AssignInheritedTypes(node->StringRange.For);
        node->StringRange.V1Out = node->StringRange.For->Expr.V1Out;
        node->StringRange.FLOut = node->StringRange.For->Expr.FLOut;
        node->StringRange.DefType = NoTree;
        break;

    case kElemental:
        node->Elemental.V1Out = node->Elemental.V1In;
        node->Elemental.FLOut = node->Elemental.FLIn;
        node->Elemental.DefType = NoTree;
        break;

    case kTableElement:
        node->TableElement.V1Out = node->TableElement.V1In;
        node->TableElement.FLOut = node->TableElement.FLIn;
        node->TableElement.DefType = NoTree;
        break;

    case kTable:
        node->Table.ExprList->ExprList.V1In = node->Table.V1In;
        node->Table.ExprList->ExprList.FLIn = node->Table.FLIn;
        AssignInheritedTypes(node->Table.ExprList);
        node->Table.V1Out = node->Table.ExprList->ExprList.V1Out;
        node->Table.FLOut = node->Table.ExprList->ExprList.FLOut;
        node->Table.DefType = SynthDefTableType(node->Table.ExprList->ExprList.DefType);
        break;

    case kUserLiteral:
        node->UserLiteral.ExprList->ExprList.V1In = node->UserLiteral.V1In;
        node->UserLiteral.ExprList->ExprList.FLIn = node->UserLiteral.FLIn;
        AssignInheritedTypes(node->UserLiteral.ExprList);
        node->UserLiteral.Type->Type.V1In = node->UserLiteral.ExprList->ExprList.V1Out;
        AssignInheritedTypes(node->UserLiteral.Type);
        node->UserLiteral.V1Out = node->UserLiteral.Type->Type.V1Out;
        node->UserLiteral.FLOut = node->UserLiteral.ExprList->ExprList.FLOut;
        node->UserLiteral.DefType = node->UserLiteral.Type;
        break;

    case kTableExpr:
        node->TableExpr.Expr->Expr.V1In = node->TableExpr.V1In;
        node->TableExpr.Expr->Expr.FLIn = node->TableExpr.FLIn;
        AssignInheritedTypes(node->TableExpr.Expr);
        node->TableExpr.V1Out = node->TableExpr.Expr->Expr.V1Out;
        node->TableExpr.FLOut = node->TableExpr.Expr->Expr.FLOut;
        node->TableExpr.DefType = node->TableExpr.Expr->Expr.DefType;
        break;

    case kTableSubscript:
        node->TableSubscript.Next->TableElement.V1In = node->TableSubscript.V1In;
        node->TableSubscript.Next->TableElement.FLIn = node->TableSubscript.FLIn;
        AssignInheritedTypes(node->TableSubscript.Next);
        node->TableSubscript.Expr->Expr.V1In = node->TableSubscript.Next->TableElement.V1Out;
        node->TableSubscript.Expr->Expr.FLIn =
            GetFieldList(node->TableSubscript.Next->TableElement.DefType);
        AssignInheritedTypes(node->TableSubscript.Expr);
        node->TableSubscript.V1Out = node->TableSubscript.Expr->Expr.V1Out;
        node->TableSubscript.FLOut = NoTree;
        node->TableSubscript.DefType = SynthDefSubscriptType(
            node->TableSubscript.Next->TableElement.DefType, node->TableSubscript.Expr->Expr.FLOut);
        break;

    case kTableRange:
        node->TableRange.Next->TableElement.V1In = node->TableRange.V1In;
        node->TableRange.Next->TableElement.FLIn = node->TableRange.FLIn;
        AssignInheritedTypes(node->TableRange.Next);
        node->TableRange.From->Expr.V1In = node->TableRange.Next->TableElement.V1Out;
        node->TableRange.From->Expr.FLIn = node->TableRange.Next->TableElement.FLOut;
        AssignInheritedTypes(node->TableRange.From);
        node->TableRange.For->Expr.V1In = node->TableRange.From->Expr.V1Out;
        node->TableRange.For->Expr.FLIn = node->TableRange.From->Expr.FLOut;
        AssignInheritedTypes(node->TableRange.For);
        node->TableRange.V1Out = node->TableRange.For->Expr.V1Out;
        node->TableRange.FLOut = node->TableRange.For->Expr.FLOut;
        node->TableRange.DefType = NoTree;
        break;

    case kElement:
        node->Element.V1Out = node->Element.V1In;
        node->Element.FLOut = node->Element.FLIn;
        node->Element.DefType = NoTree;
        break;

    case kIdentifier:
        node->Identifier.V1Out = node->Identifier.V1In;
        node->Identifier.FLOut = node->Identifier.FLIn;
        node->Identifier.DefType = SymbolType(node->Identifier.Sym);
        break;

    case kUnmappedIdentifier:
        node->UnmappedIdentifier.V1Out = node->UnmappedIdentifier.V1In;

        if (Tree_IsType(node->UnmappedIdentifier.FLIn, kFieldList))
            node->UnmappedIdentifier.FLOut =
                LookupField(node->UnmappedIdentifier.Ident, node->UnmappedIdentifier.Pos,
                            node->UnmappedIdentifier.FLIn, &node->UnmappedIdentifier.Sym);
        else if (Tree_IsType(node->UnmappedIdentifier.FLIn, kTagProList)) {
            LookupProtocolTag(node->UnmappedIdentifier.Ident, node->UnmappedIdentifier.Pos,
                              node->UnmappedIdentifier.FLIn, &node->UnmappedIdentifier.Sym);
            node->UnmappedIdentifier.FLOut = NoTree;
        } else {
            node->UnmappedIdentifier.FLOut = NoTree;
            node->UnmappedIdentifier.Sym =
                LookupSymbolInScope(node->UnmappedIdentifier.Ident, node->UnmappedIdentifier.Pos,
                                    node->UnmappedIdentifier.Scope);
        }

        node->UnmappedIdentifier.DefType = SymbolType(node->UnmappedIdentifier.Sym);
        break;

    case kElementAccess:
        node->ElementAccess.Next->Element.V1In = node->ElementAccess.V1In;
        node->ElementAccess.Next->Element.FLIn = node->ElementAccess.FLIn;
        AssignInheritedTypes(node->ElementAccess.Next);
        node->ElementAccess.V1Out = node->ElementAccess.Next->Element.V1Out;
        node->ElementAccess.FLOut = node->ElementAccess.Next->Element.FLOut;
        node->ElementAccess.DefType = NoTree;
        break;

    case kSubscript:
        node->Subscript.Next->Element.V1In = node->Subscript.V1In;
        node->Subscript.Next->Element.FLIn = node->Subscript.FLIn;
        AssignInheritedTypes(node->Subscript.Next);
        node->Subscript.Expr->Expr.V1In = node->Subscript.Next->Element.V1Out;
        node->Subscript.Expr->Expr.FLIn = GetFieldList(node->Subscript.Next->Element.DefType);
        AssignInheritedTypes(node->Subscript.Expr);
        node->Subscript.V1Out = node->Subscript.Expr->Expr.V1Out;
        node->Subscript.FLOut = NoTree;
        node->Subscript.DefType = SynthDefSubscriptType(node->Subscript.Next->Element.DefType,
                                                        node->Subscript.Expr->Expr.FLOut);
        break;

    case kRange:
        node->Range.Next->Element.V1In = node->Range.V1In;
        node->Range.Next->Element.FLIn = node->Range.FLIn;
        AssignInheritedTypes(node->Range.Next);
        node->Range.From->Expr.V1In = node->Range.Next->Element.V1Out;
        node->Range.From->Expr.FLIn = node->Range.Next->Element.FLOut;
        AssignInheritedTypes(node->Range.From);
        node->Range.For->Expr.V1In = node->Range.From->Expr.V1Out;
        node->Range.For->Expr.FLIn = node->Range.From->Expr.FLOut;
        AssignInheritedTypes(node->Range.For);
        node->Range.V1Out = node->Range.For->Expr.V1Out;
        node->Range.FLOut = node->Range.For->Expr.FLOut;
        node->Range.DefType = node->Range.Next->Element.DefType;
        break;

    case kExprList:
        node->ExprList.FLOut = node->ExprList.FLIn;
        node->ExprList.V1Out = node->ExprList.V1In;
        node->ExprList.DefType = NoTree;
        break;

    case kNoExpr:
        node->NoExpr.FLOut = node->NoExpr.FLIn;
        node->NoExpr.V1Out = node->NoExpr.V1In;
        node->NoExpr.DefType = NoTree;
        break;

    case kAnExpr:
        node->AnExpr.Next->ExprList.V1In = node->AnExpr.V1In;
        node->AnExpr.Next->ExprList.FLIn = NoTree;
        AssignInheritedTypes(node->AnExpr.Next);
        node->AnExpr.Expr->Expr.V1In = node->AnExpr.Next->ExprList.V1Out;
        node->AnExpr.Expr->Expr.FLIn = node->AnExpr.FLIn;
        AssignInheritedTypes(node->AnExpr.Expr);
        node->AnExpr.FLOut = node->AnExpr.Expr->Expr.FLOut;
        node->AnExpr.V1Out = node->AnExpr.Expr->Expr.V1Out;
        node->AnExpr.DefType = SynthDefType(node->AnExpr.Next->ExprList.DefType,
                                            node->AnExpr.Expr->Expr.DefType, NoTree);
        break;

    case kProcess:
        node->Process.SpecList->SpecList.V1In = node->Process.V1In;
        AssignInheritedTypes(node->Process.SpecList);
        node->Process.V1Out = node->Process.SpecList->SpecList.V1Out;
        break;

    case kAssign:
        node->Assign.SpecList->SpecList.V1In = node->Assign.V1In;
        AssignInheritedTypes(node->Assign.SpecList);
        node->Assign.Lval->ExprList.V1In = node->Assign.SpecList->SpecList.V1Out;
        node->Assign.Lval->ExprList.FLIn = NoTree;
        AssignInheritedTypes(node->Assign.Lval);
        node->Assign.Rval->ExprList.V1In = node->Assign.Lval->ExprList.V1Out;
        node->Assign.Rval->ExprList.FLIn = NoTree;
        AssignInheritedTypes(node->Assign.Rval);
        node->Assign.V1Out = node->Assign.Rval->ExprList.V1Out;
        break;

    case kAltType:
        node->AltType.SpecList->SpecList.V1In = node->AltType.V1In;
        AssignInheritedTypes(node->AltType.SpecList);
        node->AltType.V1Out = node->AltType.SpecList->SpecList.V1Out;
        break;

    case kAlt:
        node->Alt.SpecList->SpecList.V1In = node->Alt.V1In;
        AssignInheritedTypes(node->Alt.SpecList);
        node->Alt.AltList->AltList.V1In = node->Alt.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->Alt.AltList);
        node->Alt.V1Out = node->Alt.AltList->AltList.V1Out;
        break;

    case kAltRep:
        node->AltRep.SpecList->SpecList.V1In = node->AltRep.V1In;
        AssignInheritedTypes(node->AltRep.SpecList);
        node->AltRep.Replicator->Replicator.V1In = node->AltRep.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->AltRep.Replicator);
        node->AltRep.AltList->AltList.V1In = node->AltRep.Replicator->Replicator.V1Out;
        AssignInheritedTypes(node->AltRep.AltList);
        node->AltRep.V1Out = node->AltRep.AltList->AltList.V1Out;
        break;

    case kParType:
        node->ParType.SpecList->SpecList.V1In = node->ParType.V1In;
        AssignInheritedTypes(node->ParType.SpecList);
        node->ParType.V1Out = node->ParType.SpecList->SpecList.V1Out;
        break;

    case kPar:
        node->Par.SpecList->SpecList.V1In = node->Par.V1In;
        AssignInheritedTypes(node->Par.SpecList);
        node->Par.ProcList->ProcList.V1In = node->Par.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->Par.ProcList);
        node->Par.V1Out = node->Par.ProcList->ProcList.V1Out;
        break;

    case kParRep:
        node->ParRep.SpecList->SpecList.V1In = node->ParRep.V1In;
        AssignInheritedTypes(node->ParRep.SpecList);
        node->ParRep.Replicator->Replicator.V1In = node->ParRep.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->ParRep.Replicator);
        node->ParRep.Process->Process.V1In = node->ParRep.Replicator->Replicator.V1Out;
        AssignInheritedTypes(node->ParRep.Process);
        node->ParRep.V1Out = node->ParRep.Process->Process.V1Out;
        break;

    case kProcessor:
        node->Processor.SpecList->SpecList.V1In = node->Processor.V1In;
        AssignInheritedTypes(node->Processor.SpecList);
        node->Processor.Expr->Expr.V1In = node->Processor.SpecList->SpecList.V1Out;
        node->Processor.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->Processor.Expr);
        node->Processor.Process->Process.V1In = node->Processor.Expr->Expr.V1Out;
        AssignInheritedTypes(node->Processor.Process);
        node->Processor.V1Out = node->Processor.Process->Process.V1Out;
        break;

    case kIfType:
        node->IfType.SpecList->SpecList.V1In = node->IfType.V1In;
        AssignInheritedTypes(node->IfType.SpecList);
        node->IfType.V1Out = node->IfType.SpecList->SpecList.V1Out;
        break;

    case kIf:
        node->If.SpecList->SpecList.V1In = node->If.V1In;
        AssignInheritedTypes(node->If.SpecList);
        node->If.ChoiceList->ChoiceList.V1In = node->If.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->If.ChoiceList);
        node->If.V1Out = node->If.ChoiceList->ChoiceList.V1Out;
        break;

    case kIfRep:
        node->IfRep.SpecList->SpecList.V1In = node->IfRep.V1In;
        AssignInheritedTypes(node->IfRep.SpecList);
        node->IfRep.Replicator->Replicator.V1In = node->IfRep.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->IfRep.Replicator);
        node->IfRep.ChoiceList->ChoiceList.V1In = node->IfRep.Replicator->Replicator.V1Out;
        AssignInheritedTypes(node->IfRep.ChoiceList);
        node->IfRep.V1Out = node->IfRep.ChoiceList->ChoiceList.V1Out;
        break;

    case kInput:
        node->Input.SpecList->SpecList.V1In = node->Input.V1In;
        AssignInheritedTypes(node->Input.SpecList);
        node->Input.Element->Element.V1In = node->Input.SpecList->SpecList.V1Out;
        node->Input.Element->Element.FLIn = NoTree;
        AssignInheritedTypes(node->Input.Element);
        node->Input.ExprList->ExprList.V1In = node->Input.Element->Element.V1Out;
        node->Input.ExprList->ExprList.FLIn = GetTagProtocol(node->Input.Element->Element.DefType);
        AssignInheritedTypes(node->Input.ExprList);
        node->Input.V1Out = node->Input.ExprList->ExprList.V1Out;
        break;

    case kOutput:
        node->Output.SpecList->SpecList.V1In = node->Output.V1In;
        AssignInheritedTypes(node->Output.SpecList);
        node->Output.Element->Element.V1In = node->Output.SpecList->SpecList.V1Out;
        node->Output.Element->Element.FLIn = NoTree;
        AssignInheritedTypes(node->Output.Element);
        node->Output.ExprList->ExprList.V1In = node->Output.Element->Element.V1Out;
        node->Output.ExprList->ExprList.FLIn =
            GetTagProtocol(node->Output.Element->Element.DefType);
        AssignInheritedTypes(node->Output.ExprList);
        node->Output.V1Out = node->Output.ExprList->ExprList.V1Out;
        break;

    case kCaseIn:
        node->CaseIn.SpecList->SpecList.V1In = node->CaseIn.V1In;
        AssignInheritedTypes(node->CaseIn.SpecList);
        node->CaseIn.Element->Element.V1In = node->CaseIn.SpecList->SpecList.V1Out;
        node->CaseIn.Element->Element.FLIn = NoTree;
        AssignInheritedTypes(node->CaseIn.Element);
        node->CaseIn.CaseList->CaseList.V1In = node->CaseIn.Element->Element.V1Out;
        node->CaseIn.CaseList->CaseList.FLIn =
            GetTagProtocol(node->CaseIn.Element->Element.DefType);
        AssignInheritedTypes(node->CaseIn.CaseList);
        node->CaseIn.V1Out = node->CaseIn.CaseList->CaseList.V1Out;
        break;

    case kAfter:
        node->After.SpecList->SpecList.V1In = node->After.V1In;
        AssignInheritedTypes(node->After.SpecList);
        node->After.Element->Element.V1In = node->After.SpecList->SpecList.V1Out;
        node->After.Element->Element.FLIn = NoTree;
        AssignInheritedTypes(node->After.Element);
        node->After.Expr->Expr.V1In = node->After.Element->Element.V1Out;
        node->After.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->After.Expr);
        node->After.V1Out = node->After.Expr->Expr.V1Out;
        break;

    case kSeqRep:
        node->SeqRep.SpecList->SpecList.V1In = node->SeqRep.V1In;
        AssignInheritedTypes(node->SeqRep.SpecList);
        node->SeqRep.Replicator->Replicator.V1In = node->SeqRep.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->SeqRep.Replicator);
        node->SeqRep.Process->Process.V1In = node->SeqRep.Replicator->Replicator.V1Out;
        AssignInheritedTypes(node->SeqRep.Process);
        node->SeqRep.V1Out = node->SeqRep.Process->Process.V1Out;
        break;

    case kSeq:
        node->Seq.SpecList->SpecList.V1In = node->Seq.V1In;
        AssignInheritedTypes(node->Seq.SpecList);
        node->Seq.ProcList->ProcList.V1In = node->Seq.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->Seq.ProcList);
        node->Seq.V1Out = node->Seq.ProcList->ProcList.V1Out;
        break;

    case kCase:
        node->Case.SpecList->SpecList.V1In = node->Case.V1In;
        AssignInheritedTypes(node->Case.SpecList);
        node->Case.Selector->Expr.V1In = node->Case.SpecList->SpecList.V1Out;
        node->Case.Selector->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->Case.Selector);
        node->Case.ChoiceList->ChoiceList.V1In = node->Case.Selector->Expr.V1Out;
        AssignInheritedTypes(node->Case.ChoiceList);
        node->Case.V1Out = node->Case.ChoiceList->ChoiceList.V1Out;
        break;

    case kWhile:
        node->While.SpecList->SpecList.V1In = node->While.V1In;
        AssignInheritedTypes(node->While.SpecList);
        node->While.Expr->Expr.V1In = node->While.SpecList->SpecList.V1Out;
        node->While.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->While.Expr);
        node->While.Process->Process.V1In = node->While.Expr->Expr.V1Out;
        AssignInheritedTypes(node->While.Process);
        node->While.V1Out = node->While.Process->Process.V1Out;
        break;

    case kSkip:
        node->Skip.SpecList->SpecList.V1In = node->Skip.V1In;
        AssignInheritedTypes(node->Skip.SpecList);
        node->Skip.V1Out = node->Skip.SpecList->SpecList.V1Out;
        break;

    case kStop:
        node->Stop.SpecList->SpecList.V1In = node->Stop.V1In;
        AssignInheritedTypes(node->Stop.SpecList);
        node->Stop.V1Out = node->Stop.SpecList->SpecList.V1Out;
        break;

    case kInstance:
        node->Instance.SpecList->SpecList.V1In = node->Instance.V1In;
        AssignInheritedTypes(node->Instance.SpecList);
        node->Instance.ExprList->ExprList.V1In = node->Instance.SpecList->SpecList.V1Out;
        node->Instance.ExprList->ExprList.FLIn = NoTree;
        AssignInheritedTypes(node->Instance.ExprList);
        node->Instance.V1Out = node->Instance.ExprList->ExprList.V1Out;
        break;

    case kCCode:
        node->CCode.SpecList->SpecList.V1In = node->CCode.V1In;
        AssignInheritedTypes(node->CCode.SpecList);
        node->CCode.V1Out = node->CCode.SpecList->SpecList.V1Out;
        break;

    case kNullProcess:
        node->NullProcess.SpecList->SpecList.V1In = node->NullProcess.V1In;
        AssignInheritedTypes(node->NullProcess.SpecList);
        node->NullProcess.V1Out = node->NullProcess.SpecList->SpecList.V1Out;
        break;

    case kAltList:
        node->AltList.V1Out = node->AltList.V1In;
        break;

    case kNoAlt:
        node->NoAlt.V1Out = node->NoAlt.V1In;
        break;

    case kAnAlts:
        node->AnAlts.SpecList->SpecList.V1In = node->AnAlts.V1In;
        AssignInheritedTypes(node->AnAlts.SpecList);
        node->AnAlts.Next->AltList.V1In = node->AnAlts.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->AnAlts.Next);
        node->AnAlts.V1Out = node->AnAlts.Next->AltList.V1Out;
        break;

    case kAnAlt:
        node->AnAlt.SpecList->SpecList.V1In = node->AnAlt.V1In;
        AssignInheritedTypes(node->AnAlt.SpecList);
        node->AnAlt.Next->AltList.V1In = node->AnAlt.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->AnAlt.Next);
        node->AnAlt.Guard->Guard.V1In = node->AnAlt.Next->AltList.V1Out;
        AssignInheritedTypes(node->AnAlt.Guard);
        node->AnAlt.V1Out = node->AnAlt.Guard->Guard.V1Out;
        break;

    case kANewAlt:
        node->ANewAlt.SpecList->SpecList.V1In = node->ANewAlt.V1In;
        AssignInheritedTypes(node->ANewAlt.SpecList);
        node->ANewAlt.Next->AltList.V1In = node->ANewAlt.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->ANewAlt.Next);
        node->ANewAlt.AltType->AltType.V1In = node->ANewAlt.Next->AltList.V1Out;
        AssignInheritedTypes(node->ANewAlt.AltType);
        node->ANewAlt.V1Out = node->ANewAlt.AltType->AltType.V1Out;
        break;

    case kGuard:
        node->Guard.Expr->Expr.V1In = node->Guard.V1In;
        node->Guard.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->Guard.Expr);
        node->Guard.V1Out = node->Guard.Expr->Expr.V1Out;
        break;

    case kAltInput:
        node->AltInput.Expr->Expr.V1In = node->AltInput.V1In;
        node->AltInput.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->AltInput.Expr);
        node->AltInput.Input->Input.V1In = node->AltInput.Expr->Expr.V1Out;
        AssignInheritedTypes(node->AltInput.Input);
        node->AltInput.Process->Process.V1In = node->AltInput.Input->Input.V1Out;
        AssignInheritedTypes(node->AltInput.Process);
        node->AltInput.V1Out = node->AltInput.Process->Process.V1Out;
        break;

    case kAltTimer:
        node->AltTimer.Expr->Expr.V1In = node->AltTimer.V1In;
        node->AltTimer.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->AltTimer.Expr);
        node->AltTimer.After->After.V1In = node->AltTimer.Expr->Expr.V1Out;
        AssignInheritedTypes(node->AltTimer.After);
        node->AltTimer.Process->Process.V1In = node->AltTimer.After->After.V1Out;
        AssignInheritedTypes(node->AltTimer.Process);
        node->AltTimer.V1Out = node->AltTimer.Process->Process.V1Out;
        break;

    case kAltCaseIn:
        node->AltCaseIn.Expr->Expr.V1In = node->AltCaseIn.V1In;
        node->AltCaseIn.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->AltCaseIn.Expr);
        node->AltCaseIn.CaseIn->CaseIn.V1In = node->AltCaseIn.Expr->Expr.V1Out;
        AssignInheritedTypes(node->AltCaseIn.CaseIn);
        node->AltCaseIn.V1Out = node->AltCaseIn.CaseIn->CaseIn.V1Out;
        break;

    case kNoInput:
        node->NoInput.Expr->Expr.V1In = node->NoInput.V1In;
        node->NoInput.Expr->Expr.FLIn = NoTree;
        AssignInheritedTypes(node->NoInput.Expr);
        node->NoInput.Process->Process.V1In = node->NoInput.Expr->Expr.V1Out;
        AssignInheritedTypes(node->NoInput.Process);
        node->NoInput.V1Out = node->NoInput.Process->Process.V1Out;
        break;

    case kChoiceList:
        node->ChoiceList.DefType = NoTree;
        node->ChoiceList.V1Out = node->ChoiceList.V1In;
        break;

    case kNoChoice:
        node->NoChoice.DefType = NoTree;
        node->NoChoice.V1Out = node->NoChoice.V1In;
        break;

    case kAChoices:
        node->AChoices.DefType = NoTree;
        node->AChoices.SpecList->SpecList.V1In = node->AChoices.V1In;
        AssignInheritedTypes(node->AChoices.SpecList);
        node->AChoices.Next->ChoiceList.V1In = node->AChoices.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->AChoices.Next);
        node->AChoices.V1Out = node->AChoices.Next->ChoiceList.V1Out;
        break;

    case kAChoice:
        node->AChoice.DefType = NoTree;
        node->AChoice.SpecList->SpecList.V1In = node->AChoice.V1In;
        AssignInheritedTypes(node->AChoice.SpecList);
        node->AChoice.Next->ChoiceList.V1In = node->AChoice.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->AChoice.Next);
        node->AChoice.ExprList->ExprList.V1In = node->AChoice.Next->ChoiceList.V1Out;
        node->AChoice.ExprList->ExprList.FLIn = NoTree;
        AssignInheritedTypes(node->AChoice.ExprList);
        node->AChoice.Process->Process.V1In = node->AChoice.ExprList->ExprList.V1Out;
        AssignInheritedTypes(node->AChoice.Process);
        node->AChoice.V1Out = node->AChoice.Process->Process.V1Out;
        break;

    case kANewIf:
        node->ANewIf.DefType = NoTree;
        node->ANewIf.SpecList->SpecList.V1In = node->ANewIf.V1In;
        AssignInheritedTypes(node->ANewIf.SpecList);
        node->ANewIf.Next->ChoiceList.V1In = node->ANewIf.SpecList->SpecList.V1Out;
        AssignInheritedTypes(node->ANewIf.Next);
        node->ANewIf.IfType->IfType.V1In = node->ANewIf.Next->ChoiceList.V1Out;
        AssignInheritedTypes(node->ANewIf.IfType);
        node->ANewIf.V1Out = node->ANewIf.IfType->IfType.V1Out;
        break;

    case kProcList:
        node->ProcList.V1Out = node->ProcList.V1In;
        break;

    case kNoProcess:
        node->NoProcess.V1Out = node->NoProcess.V1In;
        break;

    case kAProcess:
        node->AProcess.Next->ProcList.V1In = node->AProcess.V1In;
        AssignInheritedTypes(node->AProcess.Next);
        node->AProcess.Process->Process.V1In = node->AProcess.Next->ProcList.V1Out;
        AssignInheritedTypes(node->AProcess.Process);
        node->AProcess.V1Out = node->AProcess.Process->Process.V1Out;
        break;

    case kCaseList:
        node->CaseList.FLOut = node->CaseList.FLIn;
        node->CaseList.V1Out = node->CaseList.V1In;
        break;

    case kNoCase:
        node->NoCase.FLOut = node->NoCase.FLIn;
        node->NoCase.V1Out = node->NoCase.V1In;
        break;

    case kACase:
        node->ACase.Next->CaseList.V1In = node->ACase.V1In;
        node->ACase.Next->CaseList.FLIn = node->ACase.FLIn;
        AssignInheritedTypes(node->ACase.Next);
        node->ACase.SpecList->SpecList.V1In = node->ACase.Next->CaseList.V1Out;
        AssignInheritedTypes(node->ACase.SpecList);
        node->ACase.ExprList->ExprList.V1In = node->ACase.SpecList->SpecList.V1Out;
        node->ACase.ExprList->ExprList.FLIn = node->ACase.FLIn;
        AssignInheritedTypes(node->ACase.ExprList);
        node->ACase.FLOut = node->ACase.ExprList->ExprList.FLOut;
        node->ACase.Process->Process.V1In = node->ACase.ExprList->ExprList.V1Out;
        AssignInheritedTypes(node->ACase.Process);
        node->ACase.V1Out = node->ACase.Process->Process.V1Out;
        break;
    default:
        break;
    }
}
