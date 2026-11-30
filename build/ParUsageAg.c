/* Propagate usage attributes and check parallel access. */

#include "ParUsageAg.h"

#define IsMVAssign(EL) (Tree_IsType(EL->AnExpr.Next, kAnExpr))
#define BIGDEPTH 10000

static void CheckUsageInOrder(tTree node);

void ParUsageAg(tTree node)
{
    BeginParUsage();
    InitOmega();
    CheckUsageInOrder(node);
}

static void CheckUsageInOrder(tTree node)
{
    switch (node->Kind) {    case kStart:

        node->Start.Process->Process.PUIn = CreateUsage(node->Start.Process->Process.Pos);
        CheckUsageInOrder(node->Start.Process);
        break;

    case kSpecList:
        node->SpecList.PUOut = node->SpecList.PUIn;
        break;

    case kNoSpec:
        node->NoSpec.PUOut = node->NoSpec.PUIn;
        break;

    case kASpec:
        node->ASpec.Spec->Spec.PUIn = node->ASpec.PUIn;
        CheckUsageInOrder(node->ASpec.Spec);
        node->ASpec.Next->SpecList.PUIn = node->ASpec.Spec->Spec.PUOut;
        CheckUsageInOrder(node->ASpec.Next);
        node->ASpec.PUOut = node->ASpec.Next->SpecList.PUOut;
        break;

    case kSpec:
        node->Spec.PUOut = node->Spec.PUIn;
        break;

    case kDeclType:
        node->DeclType.Type->Type.PUIn = node->DeclType.PUIn;
        CheckUsageInOrder(node->DeclType.Type);
        node->DeclType.PUOut = node->DeclType.Type->Type.PUOut;
        break;

    case kDecl:
        node->Decl.Type->Type.PUIn = node->Decl.PUIn;
        CheckUsageInOrder(node->Decl.Type);
        node->Decl.PUOut = node->Decl.Type->Type.PUOut;
        CheckUsageInOrder(node->Decl.IdList);
        break;

    case kIs:
        node->Is.Elemental->Elemental.RVL = NoTree;
        node->Is.Elemental->Elemental.LV = true;

        node->Is.Elemental->Elemental.PUIn = CreateUsage(node->Is.Pos);
        CheckUsageInOrder(node->Is.Elemental);

        node->Is.PUOut =
            (AddWriteUsage(node->Is.Elemental->Elemental.PUOut, node->Is.Elemental),
             CombineUsage(node->Is.PUIn, node->Is.Elemental->Elemental.PUOut, BIGDEPTH));
        node->Is.Type->Type.PUIn = node->Is.PUIn;
        CheckUsageInOrder(node->Is.Type);
        break;

    case kAVal:
        node->AVal.Type->Type.PUIn = node->AVal.PUIn;
        node->AVal.Expr->Expr.LV = false;
        CheckUsageInOrder(node->AVal.Type);
        node->AVal.Expr->Expr.PUIn = node->AVal.Type->Type.PUOut;
        CheckUsageInOrder(node->AVal.Expr);
        node->AVal.PUOut = node->AVal.Expr->Expr.PUOut;
        break;

    case kVal:
        node->Val.Expr->Expr.LV = false;

        node->Val.Expr->Expr.PUIn = CreateUsage(node->Val.Pos);
        CheckUsageInOrder(node->Val.Expr);

        node->Val.PUOut = CombineUsage(node->Val.PUIn, node->Val.Expr->Expr.PUOut, BIGDEPTH);
        node->Val.Type->Type.PUIn = node->Val.PUIn;
        CheckUsageInOrder(node->Val.Type);
        break;

    case kValRetypes:
        node->ValRetypes.Expr->Expr.LV = false;

        node->ValRetypes.Expr->Expr.PUIn = CreateUsage(node->ValRetypes.Pos);
        CheckUsageInOrder(node->ValRetypes.Expr);

        node->ValRetypes.PUOut =
            CombineUsage(node->ValRetypes.PUIn, node->ValRetypes.Expr->Expr.PUOut, BIGDEPTH);
        node->ValRetypes.Type->Type.PUIn = node->ValRetypes.PUIn;
        CheckUsageInOrder(node->ValRetypes.Type);
        break;

    case kValReshapes:
        node->ValReshapes.Expr->Expr.LV = false;

        node->ValReshapes.Expr->Expr.PUIn = CreateUsage(node->ValReshapes.Pos);
        CheckUsageInOrder(node->ValReshapes.Expr);

        node->ValReshapes.PUOut =
            CombineUsage(node->ValReshapes.PUIn, node->ValReshapes.Expr->Expr.PUOut, BIGDEPTH);
        node->ValReshapes.Type->Type.PUIn = node->ValReshapes.PUIn;
        CheckUsageInOrder(node->ValReshapes.Type);
        break;

    case kRetypes:
        node->Retypes.Elemental->Elemental.RVL = NoTree;
        node->Retypes.Elemental->Elemental.LV = true;

        node->Retypes.Elemental->Elemental.PUIn = CreateUsage(node->Retypes.Pos);
        CheckUsageInOrder(node->Retypes.Elemental);

        node->Retypes.PUOut =
            (AddWriteUsage(node->Retypes.Elemental->Elemental.PUOut, node->Retypes.Elemental),
             CombineUsage(node->Retypes.PUIn, node->Retypes.Elemental->Elemental.PUOut, BIGDEPTH));
        node->Retypes.Type->Type.PUIn = node->Retypes.PUIn;
        CheckUsageInOrder(node->Retypes.Type);
        break;

    case kReshapes:
        node->Reshapes.Elemental->Elemental.RVL = NoTree;
        node->Reshapes.Elemental->Elemental.LV = true;

        node->Reshapes.Elemental->Elemental.PUIn = CreateUsage(node->Reshapes.Pos);
        CheckUsageInOrder(node->Reshapes.Elemental);

        node->Reshapes.PUOut =
            (AddWriteUsage(node->Reshapes.Elemental->Elemental.PUOut, node->Reshapes.Elemental),
             CombineUsage(node->Reshapes.PUIn, node->Reshapes.Elemental->Elemental.PUOut,
                          BIGDEPTH));
        node->Reshapes.Type->Type.PUIn = node->Reshapes.PUIn;
        CheckUsageInOrder(node->Reshapes.Type);
        break;

    case kDefAPro:
        node->DefAPro.PUOut = node->DefAPro.PUIn;
        break;

    case kDefSeqPro:
        node->DefSeqPro.SeqProList->SeqProList.PUIn = node->DefSeqPro.PUIn;
        CheckUsageInOrder(node->DefSeqPro.SeqProList);
        node->DefSeqPro.PUOut = node->DefSeqPro.SeqProList->SeqProList.PUOut;
        break;

    case kDefTagPro:
        node->DefTagPro.TagProList->TagProList.PUIn = node->DefTagPro.PUIn;
        CheckUsageInOrder(node->DefTagPro.TagProList);
        node->DefTagPro.PUOut = node->DefTagPro.TagProList->TagProList.PUOut;
        break;

    case kDefAProc:
        node->DefAProc.Formals->Formals.PUIn = node->DefAProc.PUIn;
        CheckUsageInOrder(node->DefAProc.Formals);
        node->DefAProc.PUOut = node->DefAProc.Formals->Formals.PUOut;
        break;

    case kDefProc:
        node->DefProc.Formals->Formals.PUIn = node->DefProc.PUIn;
        CheckUsageInOrder(node->DefProc.Formals);

        node->DefProc.Process->Process.PUIn = CreateUsage(node->DefProc.Pos);
        CheckUsageInOrder(node->DefProc.Process);

        node->DefProc.PUOut = CombineUsage(node->DefProc.PUIn, node->DefProc.Process->Process.PUOut,
                                           Symbol(node->DefProc.Sym).Depth);
        break;

    case kInlineDefProc:
        node->InlineDefProc.Formals->Formals.PUIn = node->InlineDefProc.PUIn;
        CheckUsageInOrder(node->InlineDefProc.Formals);

        node->InlineDefProc.Process->Process.PUIn = CreateUsage(node->InlineDefProc.Pos);
        CheckUsageInOrder(node->InlineDefProc.Process);

        node->InlineDefProc.PUOut =
            CombineUsage(node->InlineDefProc.PUIn, node->InlineDefProc.Process->Process.PUOut,
                         Symbol(node->InlineDefProc.Sym).Depth);
        break;

    case kPrototypeProc:
        node->PrototypeProc.Formals->Formals.PUIn = node->PrototypeProc.PUIn;
        CheckUsageInOrder(node->PrototypeProc.Formals);
        node->PrototypeProc.PUOut = node->PrototypeProc.Formals->Formals.PUOut;
        break;

    case kDefAFunc:
        node->DefAFunc.TypeList->TypeList.PUIn = node->DefAFunc.PUIn;
        CheckUsageInOrder(node->DefAFunc.TypeList);
        node->DefAFunc.Formals->Formals.PUIn = node->DefAFunc.TypeList->TypeList.PUOut;
        CheckUsageInOrder(node->DefAFunc.Formals);
        node->DefAFunc.PUOut = node->DefAFunc.Formals->Formals.PUOut;
        break;

    case kDefFunc:
        node->DefFunc.TypeList->TypeList.PUIn = node->DefFunc.PUIn;
        CheckUsageInOrder(node->DefFunc.TypeList);
        node->DefFunc.Formals->Formals.PUIn = node->DefFunc.TypeList->TypeList.PUOut;
        node->DefFunc.Valof->Valof.LV = false;
        CheckUsageInOrder(node->DefFunc.Formals);

        node->DefFunc.Valof->Valof.PUIn = CreateUsage(node->DefFunc.Pos);
        CheckUsageInOrder(node->DefFunc.Valof);

        node->DefFunc.PUOut = CombineUsage(node->DefFunc.PUIn, node->DefFunc.Valof->Valof.PUOut,
                                           Symbol(node->DefFunc.Sym).Depth);
        break;

    case kInlineDefFunc:
        node->InlineDefFunc.TypeList->TypeList.PUIn = node->InlineDefFunc.PUIn;
        CheckUsageInOrder(node->InlineDefFunc.TypeList);
        node->InlineDefFunc.Formals->Formals.PUIn = node->InlineDefFunc.TypeList->TypeList.PUOut;
        node->InlineDefFunc.Valof->Valof.LV = false;
        CheckUsageInOrder(node->InlineDefFunc.Formals);

        node->InlineDefFunc.Valof->Valof.PUIn = CreateUsage(node->InlineDefFunc.Pos);
        CheckUsageInOrder(node->InlineDefFunc.Valof);

        node->InlineDefFunc.PUOut =
            CombineUsage(node->InlineDefFunc.PUIn, node->InlineDefFunc.Valof->Valof.PUOut,
                         Symbol(node->InlineDefFunc.Sym).Depth);
        break;

    case kDefIsFunc:
        node->DefIsFunc.TypeList->TypeList.PUIn = node->DefIsFunc.PUIn;
        CheckUsageInOrder(node->DefIsFunc.TypeList);
        node->DefIsFunc.Formals->Formals.PUIn = node->DefIsFunc.TypeList->TypeList.PUOut;
        CheckUsageInOrder(node->DefIsFunc.Formals);

        node->DefIsFunc.ExprList->ExprList.PUIn = CreateUsage(node->DefIsFunc.Pos);
        AddLValues(node->DefIsFunc.ExprList, false, false);
        node->DefIsFunc.ExprList->ExprList.PAR = false;
        CheckUsageInOrder(node->DefIsFunc.ExprList);

        node->DefIsFunc.PUOut =
            CombineUsage(node->DefIsFunc.PUIn, node->DefIsFunc.ExprList->ExprList.PUOut,
                         Symbol(node->DefIsFunc.Sym).Depth);
        break;

    case kInlineDefIsFunc:
        node->InlineDefIsFunc.TypeList->TypeList.PUIn = node->InlineDefIsFunc.PUIn;
        CheckUsageInOrder(node->InlineDefIsFunc.TypeList);
        node->InlineDefIsFunc.Formals->Formals.PUIn =
            node->InlineDefIsFunc.TypeList->TypeList.PUOut;
        CheckUsageInOrder(node->InlineDefIsFunc.Formals);

        node->InlineDefIsFunc.ExprList->ExprList.PUIn = CreateUsage(node->InlineDefIsFunc.Pos);
        AddLValues(node->InlineDefIsFunc.ExprList, false, false);
        node->InlineDefIsFunc.ExprList->ExprList.PAR = false;
        CheckUsageInOrder(node->InlineDefIsFunc.ExprList);

        node->InlineDefIsFunc.PUOut =
            CombineUsage(node->InlineDefIsFunc.PUIn, node->InlineDefIsFunc.ExprList->ExprList.PUOut,
                         Symbol(node->InlineDefIsFunc.Sym).Depth);
        break;

    case kPrototypeFunc:
        node->PrototypeFunc.TypeList->TypeList.PUIn = node->PrototypeFunc.PUIn;
        CheckUsageInOrder(node->PrototypeFunc.TypeList);
        node->PrototypeFunc.Formals->Formals.PUIn = node->PrototypeFunc.TypeList->TypeList.PUOut;
        CheckUsageInOrder(node->PrototypeFunc.Formals);
        node->PrototypeFunc.PUOut = node->PrototypeFunc.Formals->Formals.PUOut;
        break;

    case kNullSpec:
        node->NullSpec.PUOut = node->NullSpec.PUIn;
        break;

    case kHCode:
        node->HCode.PUOut = node->HCode.PUIn;
        break;

    case kCallFrame:
        node->CallFrame.PUOut = node->CallFrame.PUIn;
        break;

    case kParFrame:
        node->ParFrame.PUOut = node->ParFrame.PUIn;
        break;

    case kFormals:
        node->Formals.PUOut = node->Formals.PUIn;
        break;

    case kNoFormal:
        node->NoFormal.PUOut = node->NoFormal.PUIn;
        break;

    case kNoFormals:
        node->NoFormals.PUOut = node->NoFormals.PUIn;
        break;

    case kAFormal:
        node->AFormal.Next->Formals.PUIn = node->AFormal.PUIn;
        CheckUsageInOrder(node->AFormal.Next);
        node->AFormal.Type->Type.PUIn = node->AFormal.Next->Formals.PUOut;
        CheckUsageInOrder(node->AFormal.Type);
        CheckUsageInOrder(node->AFormal.By);
        node->AFormal.PUOut = node->AFormal.Type->Type.PUOut;
        break;

    case kReplicator:
        node->Replicator.For->Expr.LV = false;
        node->Replicator.From->Expr.LV = false;
        node->Replicator.From->Expr.PUIn = node->Replicator.PUIn;
        CheckUsageInOrder(node->Replicator.From);
        node->Replicator.For->Expr.PUIn = node->Replicator.From->Expr.PUOut;
        CheckUsageInOrder(node->Replicator.For);
        node->Replicator.SE =
            CheckSimpleExpr(node->Replicator.From) && CheckSimpleExpr(node->Replicator.For);

        node->Replicator.ForLE = (node->Replicator.SE) ? CreateLinExpr(node->Replicator.For) : NULL;

        node->Replicator.FromLE =
            (node->Replicator.SE) ? CreateLinExpr(node->Replicator.From) : NULL;
        node->Replicator.PUOut = node->Replicator.For->Expr.PUOut;
        break;

    case kTagProList:
        node->TagProList.PUOut = node->TagProList.PUIn;
        break;

    case kNoTagPro:
        node->NoTagPro.PUOut = node->NoTagPro.PUIn;
        break;

    case kATagPro:
        node->ATagPro.Next->TagProList.PUIn = node->ATagPro.PUIn;
        CheckUsageInOrder(node->ATagPro.Next);
        node->ATagPro.SeqProList->SeqProList.PUIn = node->ATagPro.Next->TagProList.PUOut;
        CheckUsageInOrder(node->ATagPro.SeqProList);
        node->ATagPro.PUOut = node->ATagPro.SeqProList->SeqProList.PUOut;
        break;

    case kAnId:
        CheckUsageInOrder(node->AnId.Next);
        break;

    case kType:
        node->Type.PUOut = node->Type.PUIn;
        break;

    case kArray:
        node->Array.Expr->Expr.LV = false;
        node->Array.Expr->Expr.PUIn = node->Array.PUIn;
        CheckUsageInOrder(node->Array.Expr);
        node->Array.Type->Type.PUIn = node->Array.Expr->Expr.PUOut;
        CheckUsageInOrder(node->Array.Type);
        node->Array.PUOut = node->Array.Type->Type.PUOut;
        node->Array.SE = CheckSimpleExpr(node->Array.Expr);
        node->Array.LE = (node->Array.SE) ? CreateLinExpr(node->Array.Expr) : NULL;
        break;

    case kUserArray:
        node->UserArray.Expr->Expr.LV = false;
        node->UserArray.Expr->Expr.PUIn = node->UserArray.PUIn;
        CheckUsageInOrder(node->UserArray.Expr);
        node->UserArray.Type->Type.PUIn = node->UserArray.Expr->Expr.PUOut;
        CheckUsageInOrder(node->UserArray.Type);
        node->UserArray.PUOut = node->UserArray.Type->Type.PUOut;
        node->UserArray.SE = CheckSimpleExpr(node->UserArray.Expr);
        node->UserArray.LE = (node->UserArray.SE) ? CreateLinExpr(node->UserArray.Expr) : NULL;
        break;

    case kChan:
        node->Chan.Protocol->Protocol.PUIn = node->Chan.PUIn;
        CheckUsageInOrder(node->Chan.Protocol);
        node->Chan.PUOut = node->Chan.Protocol->Protocol.PUOut;
        break;

    case kTimer:
        node->Timer.PUOut = node->Timer.PUIn;
        break;

    case kUntyped:
        node->Untyped.PUOut = node->Untyped.PUIn;
        break;

    case kUntypedByte:
        node->UntypedByte.PUOut = node->UntypedByte.PUIn;
        break;

    case kUntypedReal:
        node->UntypedReal.PUOut = node->UntypedReal.PUIn;
        break;

    case kUntypedInteger:
        node->UntypedInteger.PUOut = node->UntypedInteger.PUIn;
        break;

    case kUntypedInt:
        node->UntypedInt.PUOut = node->UntypedInt.PUIn;
        break;

    case kUntypedHex:
        node->UntypedHex.PUOut = node->UntypedHex.PUIn;
        break;

    case kPrimitive:
        node->Primitive.PUOut = node->Primitive.PUIn;
        break;

    case kNumeric:
        node->Numeric.PUOut = node->Numeric.PUIn;
        break;

    case kInteger:
        node->Integer.PUOut = node->Integer.PUIn;
        break;

    case kInt:
        node->Int.PUOut = node->Int.PUIn;
        break;

    case kUserInt:
        node->UserInt.PUOut = node->UserInt.PUIn;
        break;

    case kInt16:
        node->Int16.PUOut = node->Int16.PUIn;
        break;

    case kUserInt16:
        node->UserInt16.PUOut = node->UserInt16.PUIn;
        break;

    case kInt32:
        node->Int32.PUOut = node->Int32.PUIn;
        break;

    case kUserInt32:
        node->UserInt32.PUOut = node->UserInt32.PUIn;
        break;

    case kInt64:
        node->Int64.PUOut = node->Int64.PUIn;
        break;

    case kUserInt64:
        node->UserInt64.PUOut = node->UserInt64.PUIn;
        break;

    case kReal:
        node->Real.PUOut = node->Real.PUIn;
        break;

    case kReal32:
        node->Real32.PUOut = node->Real32.PUIn;
        break;

    case kUserReal32:
        node->UserReal32.PUOut = node->UserReal32.PUIn;
        break;

    case kReal64:
        node->Real64.PUOut = node->Real64.PUIn;
        break;

    case kUserReal64:
        node->UserReal64.PUOut = node->UserReal64.PUIn;
        break;

    case kByte:
        node->Byte.PUOut = node->Byte.PUIn;
        break;

    case kUserByte:
        node->UserByte.PUOut = node->UserByte.PUIn;
        break;

    case kBool:
        node->Bool.PUOut = node->Bool.PUIn;
        break;

    case kUserBool:
        node->UserBool.PUOut = node->UserBool.PUIn;
        break;

    case kUserStructTypes:
        node->UserStructTypes.FieldList->FieldList.PUIn = node->UserStructTypes.PUIn;
        CheckUsageInOrder(node->UserStructTypes.FieldList);
        node->UserStructTypes.PUOut = node->UserStructTypes.FieldList->FieldList.PUOut;
        break;

    case kUserDataTypes:
        node->UserDataTypes.FieldList->FieldList.PUIn = node->UserDataTypes.PUIn;
        CheckUsageInOrder(node->UserDataTypes.FieldList);
        node->UserDataTypes.PUOut = node->UserDataTypes.FieldList->FieldList.PUOut;
        break;

    case kUserRecord:
        node->UserRecord.FieldList->FieldList.PUIn = node->UserRecord.PUIn;
        CheckUsageInOrder(node->UserRecord.FieldList);
        node->UserRecord.PUOut = node->UserRecord.FieldList->FieldList.PUOut;
        break;

    case kUserPackedRecord:
        node->UserPackedRecord.FieldList->FieldList.PUIn = node->UserPackedRecord.PUIn;
        CheckUsageInOrder(node->UserPackedRecord.FieldList);
        node->UserPackedRecord.PUOut = node->UserPackedRecord.FieldList->FieldList.PUOut;
        break;

    case kUserUnion:
        node->UserUnion.FieldList->FieldList.PUIn = node->UserUnion.PUIn;
        CheckUsageInOrder(node->UserUnion.FieldList);
        node->UserUnion.PUOut = node->UserUnion.FieldList->FieldList.PUOut;
        break;

    case kUserChanRecord:
        node->UserChanRecord.FieldList->FieldList.PUIn = node->UserChanRecord.PUIn;
        CheckUsageInOrder(node->UserChanRecord.FieldList);
        node->UserChanRecord.PUOut = node->UserChanRecord.FieldList->FieldList.PUOut;
        break;

    case kTypeList:
        node->TypeList.PUOut = node->TypeList.PUIn;
        break;

    case kNoType:
        node->NoType.PUOut = node->NoType.PUIn;
        break;

    case kAType:
        node->AType.Next->TypeList.PUIn = node->AType.PUIn;
        CheckUsageInOrder(node->AType.Next);
        node->AType.Type->Type.PUIn = node->AType.Next->TypeList.PUOut;
        CheckUsageInOrder(node->AType.Type);
        node->AType.PUOut = node->AType.Type->Type.PUOut;
        break;

    case kFieldList:
        node->FieldList.PUOut = node->FieldList.PUIn;
        break;

    case kNoField:
        node->NoField.PUOut = node->NoField.PUIn;
        break;

    case kAField:
        node->AField.Next->FieldList.PUIn = node->AField.PUIn;
        CheckUsageInOrder(node->AField.Next);
        node->AField.Type->Type.PUIn = node->AField.Next->FieldList.PUOut;
        CheckUsageInOrder(node->AField.Type);
        node->AField.PUOut = node->AField.Type->Type.PUOut;
        break;

    case kProtocol:
        node->Protocol.PUOut = node->Protocol.PUIn;
        break;

    case kAny:
        node->Any.PUOut = node->Any.PUIn;
        break;

    case kNamed:
        node->Named.PUOut = node->Named.PUIn;
        break;

    case kSimple:
        node->Simple.Type->Type.PUIn = node->Simple.PUIn;
        CheckUsageInOrder(node->Simple.Type);
        node->Simple.PUOut = node->Simple.Type->Type.PUOut;
        break;

    case kCounted:
        node->Counted.Length->Type.PUIn = node->Counted.PUIn;
        CheckUsageInOrder(node->Counted.Length);
        node->Counted.Type->Type.PUIn = node->Counted.Length->Type.PUOut;
        CheckUsageInOrder(node->Counted.Type);
        node->Counted.PUOut = node->Counted.Type->Type.PUOut;
        break;

    case kSeqProList:
        node->SeqProList.PUOut = node->SeqProList.PUIn;
        break;

    case kNoSeqPro:
        node->NoSeqPro.PUOut = node->NoSeqPro.PUIn;
        break;

    case kASeqPro:
        node->ASeqPro.Next->SeqProList.PUIn = node->ASeqPro.PUIn;
        CheckUsageInOrder(node->ASeqPro.Next);
        node->ASeqPro.Protocol->Protocol.PUIn = node->ASeqPro.Next->SeqProList.PUOut;
        CheckUsageInOrder(node->ASeqPro.Protocol);
        node->ASeqPro.PUOut = node->ASeqPro.Protocol->Protocol.PUOut;
        break;

    case kExpr:
        node->Expr.PUOut = node->Expr.PUIn;
        break;

    case kBinary:
        CheckUsageInOrder(node->Binary.Op);
        node->Binary.Rop->Expr.LV = node->Binary.LV;
        node->Binary.Lop->Expr.LV = node->Binary.LV;
        node->Binary.Lop->Expr.PUIn = node->Binary.PUIn;
        CheckUsageInOrder(node->Binary.Lop);
        node->Binary.Rop->Expr.PUIn = node->Binary.Lop->Expr.PUOut;
        CheckUsageInOrder(node->Binary.Rop);
        node->Binary.PUOut = node->Binary.Rop->Expr.PUOut;
        break;

    case kUnary:
        CheckUsageInOrder(node->Unary.Op);
        node->Unary.Expr->Expr.LV = node->Unary.LV;

        if (Tree_IsType(node->Unary.Op, kSize))
            node->Unary.Expr->Expr.PUIn = NoParUsage;
        else
            node->Unary.Expr->Expr.PUIn = node->Unary.PUIn;

        CheckUsageInOrder(node->Unary.Expr);

        if (Tree_IsType(node->Unary.Op, kSize))
            node->Unary.PUOut = node->Unary.PUIn;
        else
            node->Unary.PUOut = node->Unary.Expr->Expr.PUIn;

        break;

    case kConst:
        node->Const.Type->Type.PUIn = node->Const.PUIn;
        CheckUsageInOrder(node->Const.Type);
        node->Const.PUOut = node->Const.Type->Type.PUOut;
        break;

    case kValof:
        node->Valof.ExprList->ExprList.LV = node->Valof.LV;
        node->Valof.ExprList->ExprList.PAR = false;

        node->Valof.SpecList->SpecList.PUIn = CreateUsage(node->Valof.Pos);
        CheckUsageInOrder(node->Valof.SpecList);
        node->Valof.Process->Process.PUIn = node->Valof.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->Valof.Process);
        node->Valof.ExprList->ExprList.PUIn = node->Valof.Process->Process.PUOut;
        CheckUsageInOrder(node->Valof.ExprList);

        node->Valof.PUOut =
            CombineUsage(node->Valof.PUIn, node->Valof.ExprList->ExprList.PUOut, node->Valof.VS);
        break;

    case kFuncCall:
        AddLValues(node->FuncCall.ExprList, false, false);
        node->FuncCall.ExprList->ExprList.PAR = false;
        node->FuncCall.ExprList->ExprList.PUIn = node->FuncCall.PUIn;
        CheckUsageInOrder(node->FuncCall.ExprList);
        node->FuncCall.PUOut =
            CombineFuncUsage(node->FuncCall.PUIn, SymbolKind(node->FuncCall.Sym));
        break;

    case kElementalExpr:
        node->ElementalExpr.Elemental->Elemental.RVL = NoTree;
        node->ElementalExpr.Elemental->Elemental.LV = node->ElementalExpr.LV;
        node->ElementalExpr.Elemental->Elemental.PUIn = node->ElementalExpr.PUIn;
        CheckUsageInOrder(node->ElementalExpr.Elemental);

        node->ElementalExpr.PUOut = node->ElementalExpr.Elemental->Elemental.PUOut;
        if (!((node->ElementalExpr.LV))) {
            AddReadUsage(node->ElementalExpr.PUOut, node->ElementalExpr.Elemental);
        } else if (!((AddWriteUsage(node->ElementalExpr.PUIn, node->ElementalExpr.Elemental) ||
                      (!node->ElementalExpr.PAR)))) {
            Message("Violation of occam usage rules",
                    (IS_Mode(xxUsageWarnings)) ? xxWarning : xxError,
                    node->ElementalExpr.Elemental->Elemental.Pos);
        }
        break;

    case kDefault:
        node->Default.PUOut = node->Default.PUIn;
        break;

    case kConvert:
        node->Convert.Type->Type.PUIn = node->Convert.PUIn;
        node->Convert.Expr->Expr.LV = node->Convert.LV;
        CheckUsageInOrder(node->Convert.Type);
        node->Convert.Expr->Expr.PUIn = node->Convert.Type->Type.PUOut;
        CheckUsageInOrder(node->Convert.Expr);
        node->Convert.PUOut = node->Convert.Expr->Expr.PUOut;
        break;

    case kRound:
        node->Round.Type->Type.PUIn = node->Round.PUIn;
        node->Round.Expr->Expr.LV = node->Round.LV;
        CheckUsageInOrder(node->Round.Type);
        node->Round.Expr->Expr.PUIn = node->Round.Type->Type.PUOut;
        CheckUsageInOrder(node->Round.Expr);
        node->Round.PUOut = node->Round.Expr->Expr.PUOut;
        break;

    case kTrunc:
        node->Trunc.Type->Type.PUIn = node->Trunc.PUIn;
        node->Trunc.Expr->Expr.LV = node->Trunc.LV;
        CheckUsageInOrder(node->Trunc.Type);
        node->Trunc.Expr->Expr.PUIn = node->Trunc.Type->Type.PUOut;
        CheckUsageInOrder(node->Trunc.Expr);
        node->Trunc.PUOut = node->Trunc.Expr->Expr.PUOut;
        break;

    case kMostPos:
        node->MostPos.Type->Type.PUIn = node->MostPos.PUIn;
        CheckUsageInOrder(node->MostPos.Type);
        node->MostPos.PUOut = node->MostPos.Type->Type.PUOut;
        break;

    case kMostNeg:
        node->MostNeg.Type->Type.PUIn = node->MostNeg.PUIn;
        CheckUsageInOrder(node->MostNeg.Type);
        node->MostNeg.PUOut = node->MostNeg.Type->Type.PUOut;
        break;

    case kCountArray:
        node->CountArray.Expr->Expr.LV = node->CountArray.LV;
        node->CountArray.Length->Expr.LV = node->CountArray.LV;
        node->CountArray.Length->Expr.PUIn = node->CountArray.PUIn;
        CheckUsageInOrder(node->CountArray.Length);
        node->CountArray.Expr->Expr.PUIn = node->CountArray.Length->Expr.PUOut;
        CheckUsageInOrder(node->CountArray.Expr);
        node->CountArray.PUOut = node->CountArray.Expr->Expr.PUOut;
        break;

    case kUnBound:
        node->UnBound.PUOut = node->UnBound.PUIn;
        break;

    case kBytesIn:
        node->BytesIn.PUOut = node->BytesIn.PUIn;
        break;

    case kBytesInType:
        node->BytesInType.Type->Type.PUIn = node->BytesInType.PUIn;
        CheckUsageInOrder(node->BytesInType.Type);
        node->BytesInType.PUOut = node->BytesInType.Type->Type.PUOut;
        break;

    case kBytesInExpr:
        node->BytesInExpr.Expr->Expr.LV = node->BytesInExpr.LV;
        node->BytesInExpr.Expr->Expr.PUIn = node->BytesInExpr.PUIn;
        CheckUsageInOrder(node->BytesInExpr.Expr);
        node->BytesInExpr.PUOut = node->BytesInExpr.Expr->Expr.PUOut;
        break;

    case kSizeOf:
        node->SizeOf.Type->Type.PUIn = node->SizeOf.PUIn;
        CheckUsageInOrder(node->SizeOf.Type);
        node->SizeOf.PUOut = node->SizeOf.Type->Type.PUOut;
        break;

    case kOffsetOf:
        node->OffsetOf.Type->Type.PUIn = node->OffsetOf.PUIn;
        node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.RVL = NoTree;
        node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.LV = node->OffsetOf.LV;
        CheckUsageInOrder(node->OffsetOf.Type);
        node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.PUIn =
            node->OffsetOf.Type->Type.PUOut;
        CheckUsageInOrder(node->OffsetOf.UnmappedIdentifier);
        node->OffsetOf.PUOut = node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.PUOut;
        break;

    case kStringElement:
        node->StringElement.SE = false;
        node->StringElement.PUOut = node->StringElement.PUIn;
        break;

    case kString:
        node->String.SE = CheckSimpleExpr(ExprType(node)->Array.Expr);

        node->String.LE = (node->String.SE) ? CreateLinExpr(ExprType(node)->Array.Expr) : NULL;
        TransferLinExpr(ExprType(node), node->String.LE, node->String.SE);
        node->String.Type->Type.PUIn = node->String.PUIn;
        CheckUsageInOrder(node->String.Type);
        node->String.PUOut = node->String.Type->Type.PUOut;
        break;

    case kStringSubscript:
        node->StringSubscript.Next->StringElement.LV = node->StringSubscript.LV;
        node->StringSubscript.Next->StringElement.PUIn = node->StringSubscript.PUIn;
        CheckUsageInOrder(node->StringSubscript.Next);
        node->StringSubscript.SE = CheckSimpleExpr(node->StringSubscript.Expr);

        node->StringSubscript.LE =
            (node->StringSubscript.SE) ? CreateLinExpr(node->StringSubscript.Expr) : NULL;
        if (!(!(node->StringSubscript.SE && !IsConstInt(node->StringSubscript.Expr)))) {
            SubscriptCheckLinExpr(node, node->StringSubscript.LE,
                                  ExprType(node->StringSubscript.Next));
        }
        node->StringSubscript.Expr->Expr.LV = false;
        node->StringSubscript.Expr->Expr.PUIn = node->StringSubscript.Next->StringElement.PUOut;
        CheckUsageInOrder(node->StringSubscript.Expr);
        node->StringSubscript.PUOut = node->StringSubscript.Expr->Expr.PUOut;
        break;

    case kStringRange:
        node->StringRange.SE = CheckSimpleExpr(ExprType(node)->Array.Expr);
        node->StringRange.ForLE =
            (node->StringRange.SE) ? CreateLinExpr(node->StringRange.For) : NULL;
        node->StringRange.FromLE =
            (node->StringRange.SE) ? CreateLinExpr(node->StringRange.From) : NULL;
        if (!((!node->StringRange.SE))) {
            RangeCheckLinExpr(node, node->StringRange.FromLE, node->StringRange.ForLE,
                              ExprType(node->StringRange.Next));
        }
        node->StringRange.For->Expr.LV = false;
        node->StringRange.From->Expr.LV = false;
        node->StringRange.Next->StringElement.LV = node->StringRange.LV;
        node->StringRange.Next->StringElement.PUIn = node->StringRange.PUIn;
        CheckUsageInOrder(node->StringRange.Next);
        node->StringRange.From->Expr.PUIn = node->StringRange.Next->StringElement.PUOut;
        CheckUsageInOrder(node->StringRange.From);
        node->StringRange.For->Expr.PUIn = node->StringRange.From->Expr.PUOut;
        CheckUsageInOrder(node->StringRange.For);
        TransferLinExpr(ExprType(node), node->StringRange.ForLE, node->StringRange.SE);
        node->StringRange.PUOut = node->StringRange.For->Expr.PUOut;
        break;

    case kElemental:
        node->Elemental.SE = false;
        node->Elemental.PUOut = node->Elemental.PUIn;
        break;

    case kTableElement:
        node->TableElement.SE = false;
        node->TableElement.PUOut = node->TableElement.PUIn;
        break;

    case kTable:
        AddLValues(node->Table.ExprList, node->Table.LV, node->Table.LV);
        node->Table.SE = (Tree_IsType(ElementalType(node), kArray))
                             ? CheckSimpleExpr(ElementalType(node)->Array.Expr)
                             : false;

        node->Table.LE = (node->Table.SE) ? CreateLinExpr(ElementalType(node)->Array.Expr) : NULL;
        TransferLinExpr(ElementalType(node), node->Table.LE, node->Table.SE);
        node->Table.ExprList->ExprList.PAR = false;

        node->Table.ExprList->ExprList.PUIn = CreateUsage(node->Table.Pos);
        CheckUsageInOrder(node->Table.ExprList);
        node->Table.PUOut =
            (node->Table.PUIn == NoParUsage)
                ? NoParUsage
                : CombineUsage(node->Table.PUIn, node->Table.ExprList->ExprList.PUOut, BIGDEPTH);
        break;

    case kUserLiteral:
        AddLValues(node->UserLiteral.ExprList, node->UserLiteral.LV, node->UserLiteral.LV);
        node->UserLiteral.SE = false;

        node->UserLiteral.LE =
            (node->UserLiteral.SE) ? CreateLinExpr(ElementalType(node)->Array.Expr) : NULL;
        TransferLinExpr(ElementalType(node), node->UserLiteral.LE, node->UserLiteral.SE);

        node->UserLiteral.ExprList->ExprList.PAR = false;

        node->UserLiteral.ExprList->ExprList.PUIn = CreateUsage(node->UserLiteral.Pos);
        CheckUsageInOrder(node->UserLiteral.ExprList);
        node->UserLiteral.Type->Type.PUIn = node->UserLiteral.ExprList->ExprList.PUOut;
        CheckUsageInOrder(node->UserLiteral.Type);
        node->UserLiteral.PUOut =
            (node->UserLiteral.PUIn == NoParUsage)
                ? NoParUsage
                : CombineUsage(node->UserLiteral.PUIn, node->UserLiteral.ExprList->ExprList.PUOut,
                               BIGDEPTH);
        break;

    case kTableExpr:
        node->TableExpr.Expr->Expr.LV = node->TableExpr.LV;
        node->TableExpr.Expr->Expr.PUIn = node->TableExpr.PUIn;
        CheckUsageInOrder(node->TableExpr.Expr);
        node->TableExpr.SE = false;
        node->TableExpr.PUOut = node->TableExpr.Expr->Expr.PUOut;
        break;

    case kTableSubscript:
        node->TableSubscript.Next->TableElement.RVL = node;
        node->TableSubscript.Next->TableElement.LV = node->TableSubscript.LV;
        node->TableSubscript.Next->TableElement.PUIn = node->TableSubscript.PUIn;
        CheckUsageInOrder(node->TableSubscript.Next);
        node->TableSubscript.SE = CheckSimpleExpr(node->TableSubscript.Expr);

        node->TableSubscript.LE =
            (node->TableSubscript.SE) ? CreateLinExpr(node->TableSubscript.Expr) : NULL;
        if (!(!(node->TableSubscript.SE && !IsConstInt(node->TableSubscript.Expr)))) {
            SubscriptCheckLinExpr(node, node->TableSubscript.LE,
                                  ElementType(node->TableSubscript.Next));
        }
        node->TableSubscript.Expr->Expr.LV = false;
        node->TableSubscript.Expr->Expr.PUIn = node->TableSubscript.Next->TableElement.PUOut;
        CheckUsageInOrder(node->TableSubscript.Expr);
        node->TableSubscript.PUOut = node->TableSubscript.Expr->Expr.PUOut;
        break;

    case kTableRange:
        node->TableRange.SE =
            CheckSimpleExpr(node->TableRange.From) && CheckSimpleExpr(node->TableRange.For);
        node->TableRange.ForLE = (node->TableRange.SE) ? CreateLinExpr(node->TableRange.For) : NULL;
        node->TableRange.FromLE =
            (node->TableRange.SE) ? CreateLinExpr(node->TableRange.From) : NULL;
        if (!((!node->TableRange.SE))) {
            RangeCheckLinExpr(node, node->TableRange.FromLE, node->TableRange.ForLE,
                              ElementType(node->TableRange.Next));
        }
        node->TableRange.For->Expr.LV = false;
        node->TableRange.From->Expr.LV = false;
        node->TableRange.Next->TableElement.RVL = node;
        node->TableRange.Next->TableElement.LV = node->TableRange.LV;
        node->TableRange.Next->TableElement.PUIn = node->TableRange.PUIn;
        CheckUsageInOrder(node->TableRange.Next);
        node->TableRange.From->Expr.PUIn = node->TableRange.Next->TableElement.PUOut;
        CheckUsageInOrder(node->TableRange.From);
        node->TableRange.For->Expr.PUIn = node->TableRange.From->Expr.PUOut;
        CheckUsageInOrder(node->TableRange.For);
        TransferLinExpr(ElementalType(node), node->TableRange.ForLE, node->TableRange.SE);
        node->TableRange.PUOut = node->TableRange.For->Expr.PUOut;
        break;

    case kElement:
        node->Element.SE = false;
        node->Element.PUOut = node->Element.PUIn;
        break;

    case kIdentifier:
        node->Identifier.SE = false;
        node->Identifier.PUOut = node->Identifier.PUIn;
        break;

    case kUnmappedIdentifier:
        node->UnmappedIdentifier.SE = false;
        node->UnmappedIdentifier.PUOut = node->UnmappedIdentifier.PUIn;
        break;

    case kElementAccess:
        node->ElementAccess.Next->Element.RVL = node;
        node->ElementAccess.Next->Element.LV = node->ElementAccess.LV;
        node->ElementAccess.Next->Element.PUIn = node->ElementAccess.PUIn;
        CheckUsageInOrder(node->ElementAccess.Next);
        node->ElementAccess.SE = false;
        node->ElementAccess.PUOut = node->ElementAccess.Next->Element.PUOut;
        break;

    case kSubscript:
        node->Subscript.Next->Element.RVL = node;
        node->Subscript.Next->Element.LV = node->Subscript.LV;
        node->Subscript.Next->Element.PUIn = node->Subscript.PUIn;
        CheckUsageInOrder(node->Subscript.Next);
        node->Subscript.SE = CheckSimpleExpr(node->Subscript.Expr);

        node->Subscript.LE = (node->Subscript.SE) ? CreateLinExpr(node->Subscript.Expr) : NULL;
        if (!(!(node->Subscript.SE && !IsConstInt(node->Subscript.Expr)))) {
            SubscriptCheckLinExpr(node, node->Subscript.LE, ElementType(node->Subscript.Next));
        }
        node->Subscript.Expr->Expr.LV = false;
        node->Subscript.Expr->Expr.PUIn = node->Subscript.Next->Element.PUOut;
        CheckUsageInOrder(node->Subscript.Expr);
        node->Subscript.PUOut = node->Subscript.Expr->Expr.PUOut;
        break;

    case kRange:
        node->Range.SE = CheckSimpleExpr(node->Range.From) && CheckSimpleExpr(node->Range.For);
        node->Range.ForLE = (node->Range.SE) ? CreateLinExpr(node->Range.For) : NULL;
        node->Range.FromLE = (node->Range.SE) ? CreateLinExpr(node->Range.From) : NULL;
        if (!((!node->Range.SE))) {
            RangeCheckLinExpr(node, node->Range.FromLE, node->Range.ForLE,
                              ElementType(node->Range.Next));
        }
        node->Range.For->Expr.LV = false;
        node->Range.From->Expr.LV = false;
        node->Range.Next->Element.RVL = node;
        node->Range.Next->Element.LV = node->Range.LV;
        node->Range.Next->Element.PUIn = node->Range.PUIn;
        CheckUsageInOrder(node->Range.Next);
        node->Range.From->Expr.PUIn = node->Range.Next->Element.PUOut;
        CheckUsageInOrder(node->Range.From);
        node->Range.For->Expr.PUIn = node->Range.From->Expr.PUOut;
        CheckUsageInOrder(node->Range.For);
        TransferLinExpr(ElementType(node), node->Range.ForLE, node->Range.SE);
        node->Range.PUOut = node->Range.For->Expr.PUOut;
        break;

    case kExprList:
        node->ExprList.PUOut = node->ExprList.PUIn;
        break;

    case kNoExpr:
        node->NoExpr.PUOut = node->NoExpr.PUIn;
        break;

    case kAnExpr:
        node->AnExpr.Next->ExprList.PUIn = node->AnExpr.PUIn;
        node->AnExpr.Expr->Expr.LV = node->AnExpr.LV;

        node->AnExpr.Next->ExprList.PAR = node->AnExpr.PAR;
        CheckUsageInOrder(node->AnExpr.Next);
        node->AnExpr.Expr->Expr.PUIn = node->AnExpr.Next->ExprList.PUOut;
        CheckUsageInOrder(node->AnExpr.Expr);
        node->AnExpr.PUOut = node->AnExpr.Expr->Expr.PUOut;
        if (!(!(node->AnExpr.LV &&
                AddReadUsage(node->AnExpr.PUOut, node->AnExpr.Expr->ElementalExpr.Elemental)))) {
            TempRequired(node) = false;
            ;
        }
        break;

    case kProcess:
        node->Process.SpecList->SpecList.PUIn = node->Process.PUIn;
        CheckUsageInOrder(node->Process.SpecList);
        node->Process.PUOut = node->Process.SpecList->SpecList.PUOut;
        break;

    case kAssign:
        node->Assign.SpecList->SpecList.PUIn = node->Assign.PUIn;
        CheckUsageInOrder(node->Assign.SpecList);

        node->Assign.Rval->ExprList.PUIn = CreateUsage(node->Assign.Pos);
        AddLValues(node->Assign.Rval, false, false);

        node->Assign.Rval->ExprList.PAR = false;
        CheckUsageInOrder(node->Assign.Rval);

        node->Assign.Lval->ExprList.PUIn = node->Assign.Rval->ExprList.PUOut;
        AddLValues(node->Assign.Lval, true, true);

        node->Assign.Lval->ExprList.PAR = true;
        CheckUsageInOrder(node->Assign.Lval);

        node->Assign.PUOut = CombineUsage(node->Assign.SpecList->SpecList.PUOut,
                                          node->Assign.Lval->ExprList.PUOut, BIGDEPTH);
        break;

    case kAltType:
        node->AltType.SpecList->SpecList.PUIn = node->AltType.PUIn;
        CheckUsageInOrder(node->AltType.SpecList);
        node->AltType.PUOut = node->AltType.SpecList->SpecList.PUOut;
        break;

    case kAlt:
        node->Alt.SpecList->SpecList.PUIn = node->Alt.PUIn;
        CheckUsageInOrder(node->Alt.SpecList);
        node->Alt.AltList->AltList.PUIn = node->Alt.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->Alt.AltList);
        node->Alt.PUOut = node->Alt.AltList->AltList.PUOut;
        break;

    case kAltRep:
        node->AltRep.SpecList->SpecList.PUIn = node->AltRep.PUIn;
        CheckUsageInOrder(node->AltRep.SpecList);
        node->AltRep.Replicator->Replicator.PUIn = node->AltRep.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->AltRep.Replicator);
        node->AltRep.AltList->AltList.PUIn = node->AltRep.Replicator->Replicator.PUOut;
        CheckUsageInOrder(node->AltRep.AltList);
        node->AltRep.PUOut = node->AltRep.AltList->AltList.PUOut;
        break;

    case kParType:
        node->ParType.SpecList->SpecList.PUIn = node->ParType.PUIn;
        CheckUsageInOrder(node->ParType.SpecList);
        node->ParType.PUOut = node->ParType.SpecList->SpecList.PUOut;
        break;

    case kPar:
        node->Par.ProcList->ProcList.Pos = node->Par.Pos;

        node->Par.ProcList->ProcList.PAR = true;
        node->Par.SpecList->SpecList.PUIn = node->Par.PUIn;
        CheckUsageInOrder(node->Par.SpecList);
        node->Par.ProcList->ProcList.PUIn = node->Par.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->Par.ProcList);

        node->Par.PUOut =
            CombineUsage(node->Par.PUIn, node->Par.ProcList->ProcList.PUOut, BIGDEPTH);
        break;

    case kParRep:
        node->ParRep.SpecList->SpecList.PUIn = node->ParRep.PUIn;
        CheckUsageInOrder(node->ParRep.SpecList);
        node->ParRep.Replicator->Replicator.PUIn = node->ParRep.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->ParRep.Replicator);

        node->ParRep.Process->Process.PUIn = CreateUsage(node->ParRep.Pos);
        CheckUsageInOrder(node->ParRep.Process);

        node->ParRep.PUOut = CheckRepUsage(node->ParRep.PUIn, node->ParRep.Process->Process.PUOut,
                                           node->ParRep.Replicator, node->ParRep.Pos,
                                           Symbol(node->ParRep.Sym).Depth);
        break;

    case kProcessor:
        node->Processor.Expr->Expr.LV = false;
        node->Processor.SpecList->SpecList.PUIn = node->Processor.PUIn;
        CheckUsageInOrder(node->Processor.SpecList);
        node->Processor.Expr->Expr.PUIn = node->Processor.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->Processor.Expr);
        node->Processor.Process->Process.PUIn = node->Processor.Expr->Expr.PUOut;
        CheckUsageInOrder(node->Processor.Process);
        node->Processor.PUOut = node->Processor.Process->Process.PUOut;
        break;

    case kIfType:
        node->IfType.SpecList->SpecList.PUIn = node->IfType.PUIn;
        CheckUsageInOrder(node->IfType.SpecList);
        node->IfType.PUOut = node->IfType.SpecList->SpecList.PUOut;
        break;

    case kIf:
        node->If.SpecList->SpecList.PUIn = node->If.PUIn;
        CheckUsageInOrder(node->If.SpecList);
        node->If.ChoiceList->ChoiceList.PUIn = node->If.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->If.ChoiceList);
        node->If.PUOut = node->If.ChoiceList->ChoiceList.PUOut;
        break;

    case kIfRep:
        node->IfRep.SpecList->SpecList.PUIn = node->IfRep.PUIn;
        CheckUsageInOrder(node->IfRep.SpecList);
        node->IfRep.Replicator->Replicator.PUIn = node->IfRep.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->IfRep.Replicator);
        node->IfRep.ChoiceList->ChoiceList.PUIn = node->IfRep.Replicator->Replicator.PUOut;
        CheckUsageInOrder(node->IfRep.ChoiceList);
        node->IfRep.PUOut = node->IfRep.ChoiceList->ChoiceList.PUOut;
        break;

    case kInput:
        node->Input.SpecList->SpecList.PUIn = node->Input.PUIn;
        node->Input.Element->Element.RVL = NoTree;
        node->Input.Element->Element.LV = true;
        CheckUsageInOrder(node->Input.SpecList);
        node->Input.Element->Element.PUIn = node->Input.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->Input.Element);
        node->Input.ExprList->ExprList.PUIn = node->Input.Element->Element.PUOut;
        AddLValues(node->Input.ExprList, true, false);
        node->Input.ExprList->ExprList.PAR = false;
        CheckUsageInOrder(node->Input.ExprList);
        if (!(AddWriteUsage(node->Input.ExprList->ExprList.PUOut, node->Input.Element))) {
            ;
        }
        node->Input.PUOut = node->Input.ExprList->ExprList.PUOut;
        break;

    case kOutput:
        node->Output.SpecList->SpecList.PUIn = node->Output.PUIn;
        node->Output.Element->Element.RVL = NoTree;
        node->Output.Element->Element.LV = true;
        CheckUsageInOrder(node->Output.SpecList);
        node->Output.Element->Element.PUIn = node->Output.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->Output.Element);
        node->Output.ExprList->ExprList.PUIn = node->Output.Element->Element.PUOut;
        AddLValues(node->Output.ExprList, false, false);
        node->Output.ExprList->ExprList.PAR = false;
        CheckUsageInOrder(node->Output.ExprList);
        if (!(AddWriteUsage(node->Output.ExprList->ExprList.PUOut, node->Output.Element))) {
            ;
        }
        node->Output.PUOut = node->Output.ExprList->ExprList.PUOut;
        break;

    case kCaseIn:
        node->CaseIn.SpecList->SpecList.PUIn = node->CaseIn.PUIn;
        node->CaseIn.Element->Element.RVL = NoTree;
        node->CaseIn.Element->Element.LV = true;
        CheckUsageInOrder(node->CaseIn.SpecList);
        node->CaseIn.Element->Element.PUIn = node->CaseIn.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->CaseIn.Element);
        node->CaseIn.CaseList->CaseList.PUIn = node->CaseIn.Element->Element.PUOut;
        CheckUsageInOrder(node->CaseIn.CaseList);
        if (!(AddWriteUsage(node->CaseIn.CaseList->CaseList.PUOut, node->CaseIn.Element))) {
            ;
        }
        node->CaseIn.PUOut = node->CaseIn.CaseList->CaseList.PUOut;
        break;

    case kAfter:
        node->After.SpecList->SpecList.PUIn = node->After.PUIn;
        node->After.Expr->Expr.LV = false;
        node->After.Element->Element.RVL = NoTree;
        node->After.Element->Element.LV = true;
        CheckUsageInOrder(node->After.SpecList);
        node->After.Element->Element.PUIn = node->After.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->After.Element);
        node->After.Expr->Expr.PUIn = node->After.Element->Element.PUOut;
        CheckUsageInOrder(node->After.Expr);
        if (!(AddWriteUsage(node->After.Expr->Expr.PUOut, node->After.Element))) {
            ;
        }
        node->After.PUOut = node->After.Expr->Expr.PUOut;
        break;

    case kSeqRep:
        node->SeqRep.SpecList->SpecList.PUIn = node->SeqRep.PUIn;
        CheckUsageInOrder(node->SeqRep.SpecList);
        node->SeqRep.Replicator->Replicator.PUIn = node->SeqRep.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->SeqRep.Replicator);
        node->SeqRep.Process->Process.PUIn = node->SeqRep.Replicator->Replicator.PUOut;
        CheckUsageInOrder(node->SeqRep.Process);
        node->SeqRep.PUOut = node->SeqRep.Process->Process.PUOut;
        break;

    case kSeq:
        node->Seq.SpecList->SpecList.PUIn = node->Seq.PUIn;
        node->Seq.ProcList->ProcList.Pos = node->Seq.Pos;

        node->Seq.ProcList->ProcList.PAR = false;
        CheckUsageInOrder(node->Seq.SpecList);
        node->Seq.ProcList->ProcList.PUIn = node->Seq.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->Seq.ProcList);
        node->Seq.PUOut = node->Seq.ProcList->ProcList.PUOut;
        break;

    case kCase:
        node->Case.SpecList->SpecList.PUIn = node->Case.PUIn;
        node->Case.Selector->Expr.LV = false;
        CheckUsageInOrder(node->Case.SpecList);
        node->Case.Selector->Expr.PUIn = node->Case.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->Case.Selector);
        node->Case.ChoiceList->ChoiceList.PUIn = node->Case.Selector->Expr.PUOut;
        CheckUsageInOrder(node->Case.ChoiceList);
        node->Case.PUOut = node->Case.ChoiceList->ChoiceList.PUOut;
        break;

    case kWhile:
        node->While.SpecList->SpecList.PUIn = node->While.PUIn;
        node->While.Expr->Expr.LV = false;
        CheckUsageInOrder(node->While.SpecList);
        node->While.Expr->Expr.PUIn = node->While.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->While.Expr);
        node->While.Process->Process.PUIn = node->While.Expr->Expr.PUOut;
        CheckUsageInOrder(node->While.Process);
        node->While.PUOut = node->While.Process->Process.PUOut;
        break;

    case kSkip:
        node->Skip.SpecList->SpecList.PUIn = node->Skip.PUIn;
        CheckUsageInOrder(node->Skip.SpecList);
        node->Skip.PUOut = node->Skip.SpecList->SpecList.PUOut;
        break;

    case kStop:
        node->Stop.SpecList->SpecList.PUIn = node->Stop.PUIn;
        CheckUsageInOrder(node->Stop.SpecList);
        node->Stop.PUOut = node->Stop.SpecList->SpecList.PUOut;
        break;

    case kInstance:
        node->Instance.SpecList->SpecList.PUIn = node->Instance.PUIn;
        CheckUsageInOrder(node->Instance.SpecList);

        node->Instance.ExprList->ExprList.PUIn = CreateUsage(node->Instance.Pos);
        AddInstanceLValues(SymbolKind(node->Instance.Sym)->DefAProc.Formals,
                           node->Instance.ExprList);

        node->Instance.ExprList->ExprList.PAR = true;
        CheckUsageInOrder(node->Instance.ExprList);

        if (Tree_IsType(SymbolKind(node->Instance.Sym), kDefProc)) {
            AllowNoAbbrevInProc(node->Instance.Sym, node->Instance.Scope,
                                SymbolKind(node->Instance.Sym)->DefProc.Process->Process.PUOut,
                                node->Instance.Pos);
            node->Instance.PUOut =
                CheckUsage(node->Instance.ExprList->ExprList.PUOut,
                           SymbolKind(node->Instance.Sym)->DefProc.Process->Process.PUOut,
                           node->Instance.Pos, Symbol(node->Instance.Sym).Depth);
        };
        node->Instance.PUOut = CombineUsage(node->Instance.SpecList->SpecList.PUOut,
                                            node->Instance.ExprList->ExprList.PUOut, BIGDEPTH);

        break;

    case kCCode:
        node->CCode.SpecList->SpecList.PUIn = node->CCode.PUIn;
        CheckUsageInOrder(node->CCode.SpecList);
        node->CCode.PUOut = node->CCode.SpecList->SpecList.PUOut;
        break;

    case kNullProcess:
        node->NullProcess.SpecList->SpecList.PUIn = node->NullProcess.PUIn;
        CheckUsageInOrder(node->NullProcess.SpecList);
        node->NullProcess.PUOut = node->NullProcess.SpecList->SpecList.PUOut;
        break;

    case kAltList:
        node->AltList.PUOut = node->AltList.PUIn;
        break;

    case kNoAlt:
        node->NoAlt.PUOut = node->NoAlt.PUIn;
        break;

    case kAnAlts:
        node->AnAlts.SpecList->SpecList.PUIn = node->AnAlts.PUIn;
        CheckUsageInOrder(node->AnAlts.SpecList);
        node->AnAlts.Next->AltList.PUIn = node->AnAlts.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->AnAlts.Next);
        node->AnAlts.PUOut = node->AnAlts.Next->AltList.PUOut;
        break;

    case kAnAlt:
        node->AnAlt.SpecList->SpecList.PUIn = node->AnAlt.PUIn;
        CheckUsageInOrder(node->AnAlt.SpecList);
        node->AnAlt.Next->AltList.PUIn = node->AnAlt.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->AnAlt.Next);
        node->AnAlt.Guard->Guard.PUIn = node->AnAlt.Next->AltList.PUOut;
        CheckUsageInOrder(node->AnAlt.Guard);
        node->AnAlt.PUOut = node->AnAlt.Guard->Guard.PUOut;
        break;

    case kANewAlt:
        node->ANewAlt.SpecList->SpecList.PUIn = node->ANewAlt.PUIn;
        CheckUsageInOrder(node->ANewAlt.SpecList);
        node->ANewAlt.Next->AltList.PUIn = node->ANewAlt.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->ANewAlt.Next);
        node->ANewAlt.AltType->AltType.PUIn = node->ANewAlt.Next->AltList.PUOut;
        CheckUsageInOrder(node->ANewAlt.AltType);
        node->ANewAlt.PUOut = node->ANewAlt.AltType->AltType.PUOut;
        break;

    case kGuard:
        node->Guard.Expr->Expr.LV = false;
        node->Guard.Expr->Expr.PUIn = node->Guard.PUIn;
        CheckUsageInOrder(node->Guard.Expr);
        node->Guard.PUOut = node->Guard.Expr->Expr.PUOut;
        break;

    case kAltInput:
        node->AltInput.Expr->Expr.LV = false;
        node->AltInput.Expr->Expr.PUIn = node->AltInput.PUIn;
        CheckUsageInOrder(node->AltInput.Expr);
        node->AltInput.Input->Input.PUIn = node->AltInput.Expr->Expr.PUOut;
        CheckUsageInOrder(node->AltInput.Input);
        node->AltInput.Process->Process.PUIn = node->AltInput.Input->Input.PUOut;
        CheckUsageInOrder(node->AltInput.Process);
        node->AltInput.PUOut = node->AltInput.Process->Process.PUOut;
        break;

    case kAltTimer:
        node->AltTimer.Expr->Expr.LV = false;
        node->AltTimer.Expr->Expr.PUIn = node->AltTimer.PUIn;
        CheckUsageInOrder(node->AltTimer.Expr);
        node->AltTimer.After->After.PUIn = node->AltTimer.Expr->Expr.PUOut;
        CheckUsageInOrder(node->AltTimer.After);
        node->AltTimer.Process->Process.PUIn = node->AltTimer.After->After.PUOut;
        CheckUsageInOrder(node->AltTimer.Process);
        node->AltTimer.PUOut = node->AltTimer.Process->Process.PUOut;
        break;

    case kAltCaseIn:
        node->AltCaseIn.Expr->Expr.LV = false;
        node->AltCaseIn.Expr->Expr.PUIn = node->AltCaseIn.PUIn;
        CheckUsageInOrder(node->AltCaseIn.Expr);
        node->AltCaseIn.CaseIn->CaseIn.PUIn = node->AltCaseIn.Expr->Expr.PUOut;
        CheckUsageInOrder(node->AltCaseIn.CaseIn);
        node->AltCaseIn.PUOut = node->AltCaseIn.CaseIn->CaseIn.PUOut;
        break;

    case kNoInput:
        node->NoInput.Expr->Expr.LV = false;
        node->NoInput.Expr->Expr.PUIn = node->NoInput.PUIn;
        CheckUsageInOrder(node->NoInput.Expr);
        node->NoInput.Process->Process.PUIn = node->NoInput.Expr->Expr.PUOut;
        CheckUsageInOrder(node->NoInput.Process);
        node->NoInput.PUOut = node->NoInput.Process->Process.PUOut;
        break;

    case kChoiceList:
        node->ChoiceList.PUOut = node->ChoiceList.PUIn;
        break;

    case kNoChoice:
        node->NoChoice.PUOut = node->NoChoice.PUIn;
        break;

    case kAChoices:
        node->AChoices.SpecList->SpecList.PUIn = node->AChoices.PUIn;
        CheckUsageInOrder(node->AChoices.SpecList);
        node->AChoices.Next->ChoiceList.PUIn = node->AChoices.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->AChoices.Next);
        node->AChoices.PUOut = node->AChoices.Next->ChoiceList.PUOut;
        break;

    case kAChoice:
        node->AChoice.SpecList->SpecList.PUIn = node->AChoice.PUIn;
        CheckUsageInOrder(node->AChoice.SpecList);
        node->AChoice.Next->ChoiceList.PUIn = node->AChoice.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->AChoice.Next);
        node->AChoice.ExprList->ExprList.PUIn = node->AChoice.Next->ChoiceList.PUOut;
        AddLValues(node->AChoice.ExprList, false, false);
        node->AChoice.ExprList->ExprList.PAR = false;
        CheckUsageInOrder(node->AChoice.ExprList);
        node->AChoice.Process->Process.PUIn = node->AChoice.ExprList->ExprList.PUOut;
        CheckUsageInOrder(node->AChoice.Process);
        node->AChoice.PUOut = node->AChoice.Process->Process.PUOut;
        break;

    case kANewIf:
        node->ANewIf.SpecList->SpecList.PUIn = node->ANewIf.PUIn;
        CheckUsageInOrder(node->ANewIf.SpecList);
        node->ANewIf.Next->ChoiceList.PUIn = node->ANewIf.SpecList->SpecList.PUOut;
        CheckUsageInOrder(node->ANewIf.Next);
        node->ANewIf.IfType->IfType.PUIn = node->ANewIf.Next->ChoiceList.PUOut;
        CheckUsageInOrder(node->ANewIf.IfType);
        node->ANewIf.PUOut = node->ANewIf.IfType->IfType.PUOut;
        break;

    case kProcList:
        node->ProcList.PUOut = node->ProcList.PUIn;
        break;

    case kNoProcess:

        node->NoProcess.PUOut =
            (node->NoProcess.PAR) ? CreateUsage(node->NoProcess.Pos) : node->NoProcess.PUIn;
        break;

    case kAProcess:
        node->AProcess.Next->ProcList.Pos = node->AProcess.Pos;
        node->AProcess.Next->ProcList.PAR = node->AProcess.PAR;
        node->AProcess.Next->ProcList.PUIn = node->AProcess.PUIn;
        CheckUsageInOrder(node->AProcess.Next);

        node->AProcess.Process->Process.PUIn = (node->AProcess.PAR)
                                                   ? CreateUsage(node->AProcess.Pos)
                                                   : node->AProcess.Next->ProcList.PUOut;
        CheckUsageInOrder(node->AProcess.Process);

        node->AProcess.PUOut =
            (node->AProcess.PAR)
                ? CheckUsage(node->AProcess.Next->ProcList.PUOut,
                             node->AProcess.Process->Process.PUOut,
                             node->AProcess.Process->Process.Pos, Symbol(node->AProcess.Sym).Depth)
                : node->AProcess.Next->ProcList.PUOut;
        break;

    case kCaseList:
        node->CaseList.PUOut = node->CaseList.PUIn;
        break;

    case kNoCase:
        node->NoCase.PUOut = node->NoCase.PUIn;
        break;

    case kACase:
        node->ACase.Next->CaseList.PUIn = node->ACase.PUIn;
        CheckUsageInOrder(node->ACase.Next);
        node->ACase.SpecList->SpecList.PUIn = node->ACase.Next->CaseList.PUOut;
        CheckUsageInOrder(node->ACase.SpecList);
        node->ACase.ExprList->ExprList.PUIn = node->ACase.SpecList->SpecList.PUOut;
        AddLValues(node->ACase.ExprList, false, false);
        node->ACase.ExprList->ExprList.PAR = false;
        CheckUsageInOrder(node->ACase.ExprList);
        node->ACase.Process->Process.PUIn = node->ACase.ExprList->ExprList.PUOut;
        CheckUsageInOrder(node->ACase.Process);
        node->ACase.PUOut = node->ACase.Process->Process.PUOut;
        break;

    case kAnAccess:
        CheckUsageInOrder(node->AnAccess.ElementList);
        CheckUsageInOrder(node->AnAccess.Next);
        break;

    case kAnElement:
        CheckUsageInOrder(node->AnElement.Next);
        node->AnElement.Element->Element.RVL = NoTree;

        Message("internal error- traversed AnElement node", xxFatal,
                node->AnElement.Element->Element.Pos);
        CheckUsageInOrder(node->AnElement.Element);
        break;

    case kNoElement:
        break;
    default:
        break;
    }
}
