/* Evaluate type attributes in dependency order. */

#include "TypeChkAg.h"

static tTree T;
/* Range-check attributes computed before lowering survive the second pass. */
static bool initial_type_check = true;

static void CheckTypesInOrder(tTree node);

void TypeChkAg(tTree node)
{
    CheckTypesInOrder(node);
    initial_type_check = false;
}

static void CheckTypesInOrder(tTree node)
{
    switch (node->Kind) {    case kStart:
        node->Start.Process->Process.VIn = 0;
        node->Start.Process->Process.VS = 0;
        CheckTypesInOrder(node->Start.Process);
        break;

    case kSpecList:
        node->SpecList.VOut = node->SpecList.VIn;
        break;

    case kNoSpec:
        node->NoSpec.VOut = node->NoSpec.VIn;
        break;

    case kASpec:
        node->ASpec.Spec->Spec.VS = node->ASpec.VS;
        node->ASpec.Next->SpecList.VS = node->ASpec.VS;
        node->ASpec.Spec->Spec.VIn = node->ASpec.VIn;
        CheckTypesInOrder(node->ASpec.Spec);
        node->ASpec.Next->SpecList.VIn = node->ASpec.Spec->Spec.VOut;
        CheckTypesInOrder(node->ASpec.Next);
        node->ASpec.VOut = node->ASpec.Next->SpecList.VOut;
        break;

    case kSpec:
        node->Spec.VOut = node->Spec.VIn;
        break;

    case kDeclType:
        node->DeclType.Type->Type.VIn = node->DeclType.VIn;
        CheckTypesInOrder(node->DeclType.Type);
        node->DeclType.VOut = node->DeclType.Type->Type.VOut;
        if (!(CheckValidDeclType(node->DeclType.Type))) {
            Message("Invalid type for named type", xxError, node->DeclType.Pos);
        } else if (!(CheckValidUserType(node->DeclType.Type))) {
            Message("User struct has fields of inappropriate type", xxError, node->DeclType.Pos);
        }
        break;

    case kDecl:
        node->Decl.Type->Type.VIn = node->Decl.VIn;
        CheckTypesInOrder(node->Decl.Type);
        node->Decl.VOut = node->Decl.Type->Type.VOut;
        CheckTypesInOrder(node->Decl.IdList);
        if (!(CheckValidDeclType(node->Decl.Type))) {
            Message("Invalid type for declaration", xxError, node->Decl.Pos);
        }
        break;

    case kIs:
        node->Is.Type->Type.VIn = node->Is.VIn;
        CheckTypesInOrder(node->Is.Type);
        node->Is.Elemental->Elemental.VIn = node->Is.Type->Type.VOut;
        node->Is.Elemental->Elemental.U = xxUsed;
        node->Is.Elemental->Elemental.InhType = NoTree;
        CheckTypesInOrder(node->Is.Elemental);
        node->Is.VOut = node->Is.Elemental->Elemental.VOut;
        node->Is.U = xxUnused;
        SymbolType(node->Is.Sym) =
            TypeAbbrev(node->Is.Type, node->Is.Elemental->Elemental.SynType, node->Is.Pos);
        ;
        if (!((node->Is.Elemental->Elemental.W))) {
            Message("Abbreviated element is not assignable", xxError, node->Is.Pos);
        }
        node->Is.Elemental = ReduceElemental(node->Is.Elemental);
        ;
        break;

    case kAVal:
        node->AVal.Type->Type.VIn = node->AVal.VIn;
        CheckTypesInOrder(node->AVal.Type);
        node->AVal.Expr->Expr.VIn = node->AVal.Type->Type.VOut;
        node->AVal.Expr->Expr.InhType = DefaultType(node->AVal.Expr);
        CheckTypesInOrder(node->AVal.Expr);
        node->AVal.VOut = node->AVal.Expr->Expr.VOut;
        break;

    case kVal:
        node->Val.Type->Type.VIn = node->Val.VIn;
        CheckTypesInOrder(node->Val.Type);
        node->Val.Expr->Expr.VIn = node->Val.Type->Type.VOut;
        node->Val.Expr->Expr.InhType = InheritLhsType(node->Val.Type, DefaultType(node->Val.Expr));
        CheckTypesInOrder(node->Val.Expr);
        node->Val.VOut = node->Val.Expr->Expr.VOut;
        if (!((!IsChanOrTimerType(node->Val.Expr->Expr.SynType)))) {
            Message("Cannot VAL abbreviate a CHAN or TIMER", xxError, node->Val.Pos);
        }
        SymbolType(node->Val.Sym) =
            TypeAbbrev(node->Val.Type, node->Val.Expr->Expr.SynType, node->Val.Pos);
        ;
        break;

    case kValRetypes:
        node->ValRetypes.Type->Type.VIn = node->ValRetypes.VIn;
        CheckTypesInOrder(node->ValRetypes.Type);
        node->ValRetypes.Expr->Expr.VIn = node->ValRetypes.Type->Type.VOut;
        node->ValRetypes.Expr->Expr.InhType = DefaultType(node->ValRetypes.Expr);
        CheckTypesInOrder(node->ValRetypes.Expr);
        node->ValRetypes.VOut = node->ValRetypes.Expr->Expr.VOut;
        TypeCheckRetypes(node, node->ValRetypes.Type, node->ValRetypes.Expr->Expr.SynType,
                         node->ValRetypes.Pos);
        break;

    case kValReshapes:
        node->ValReshapes.Type->Type.VIn = node->ValReshapes.VIn;
        CheckTypesInOrder(node->ValReshapes.Type);
        node->ValReshapes.Expr->Expr.VIn = node->ValReshapes.Type->Type.VOut;
        node->ValReshapes.Expr->Expr.InhType = DefaultType(node->ValReshapes.Expr);
        CheckTypesInOrder(node->ValReshapes.Expr);
        node->ValReshapes.VOut = node->ValReshapes.Expr->Expr.VOut;
        if (!((IsArrayType(node->ValReshapes.Type) &&
               IsArrayType(node->ValReshapes.Expr->Expr.SynType) &&
               SameBaseType(node->ValReshapes.Type, node->ValReshapes.Expr->Expr.SynType)))) {
            Message("Only allowed to reshape arrays to same base type", xxError,
                    node->ValReshapes.Pos);
        }
        TypeCheckRetypes(node, node->ValReshapes.Type, node->ValReshapes.Expr->Expr.SynType,
                         node->ValReshapes.Pos);
        break;

    case kRetypes:
        node->Retypes.Type->Type.VIn = node->Retypes.VIn;
        CheckTypesInOrder(node->Retypes.Type);
        node->Retypes.Elemental->Elemental.VIn = node->Retypes.Type->Type.VOut;
        node->Retypes.Elemental->Elemental.U = xxUsed;
        node->Retypes.Elemental->Elemental.InhType = NoTree;
        CheckTypesInOrder(node->Retypes.Elemental);
        node->Retypes.VOut = node->Retypes.Elemental->Elemental.VOut;
        TypeCheckRetypes(node, node->Retypes.Type, node->Retypes.Elemental->Elemental.SynType,
                         node->Retypes.Pos);
        if (!((node->Retypes.Elemental->Elemental.W))) {
            Message("Retyped element is not assignable", xxError, node->Retypes.Pos);
        }
        node->Retypes.Elemental = ReduceElemental(node->Retypes.Elemental);
        ;
        break;

    case kReshapes:
        node->Reshapes.Type->Type.VIn = node->Reshapes.VIn;
        CheckTypesInOrder(node->Reshapes.Type);
        node->Reshapes.Elemental->Elemental.VIn = node->Reshapes.Type->Type.VOut;
        node->Reshapes.Elemental->Elemental.U = xxUsed;
        node->Reshapes.Elemental->Elemental.InhType = NoTree;
        CheckTypesInOrder(node->Reshapes.Elemental);
        node->Reshapes.VOut = node->Reshapes.Elemental->Elemental.VOut;
        if (!((IsArrayType(node->Reshapes.Type) &&
               IsArrayType(node->Reshapes.Elemental->Elemental.SynType) &&
               SameBaseType(node->Reshapes.Type, node->Reshapes.Elemental->Elemental.SynType)))) {
            Message("Only allowed to reshape arrays to same base type", xxError,
                    node->Reshapes.Pos);
        }
        TypeCheckRetypes(node, node->Reshapes.Type, node->Reshapes.Elemental->Elemental.SynType,
                         node->Reshapes.Pos);
        if (!((node->Reshapes.Elemental->Elemental.W))) {
            Message("Retyped element is not assignable", xxError, node->Reshapes.Pos);
        }
        node->Reshapes.Elemental = ReduceElemental(node->Reshapes.Elemental);
        ;
        break;

    case kDefAPro:
        node->DefAPro.VOut = node->DefAPro.VIn;
        break;

    case kDefSeqPro:
        node->DefSeqPro.VOut = node->DefSeqPro.VIn;
        CheckTypesInOrder(node->DefSeqPro.SeqProList);
        break;

    case kDefTagPro:
        node->DefTagPro.VOut = node->DefTagPro.VIn;
        CheckTypesInOrder(node->DefTagPro.TagProList);
        break;

    case kDefAProc:
        node->DefAProc.Formals->Formals.VIn = node->DefAProc.VIn;
        node->DefAProc.Formals->Formals.InPrototype = false;
        CheckTypesInOrder(node->DefAProc.Formals);
        node->DefAProc.VOut = node->DefAProc.Formals->Formals.VOut;
        node->DefAProc.U = xxUnused;
        break;

    case kDefProc:
        node->DefProc.Formals->Formals.VIn = node->DefProc.VIn;
        node->DefProc.Formals->Formals.InPrototype = false;
        CheckTypesInOrder(node->DefProc.Formals);
        node->DefProc.Process->Process.VIn = node->DefProc.Formals->Formals.VOut;
        node->DefProc.Process->Process.VS = node->DefProc.VS;
        CheckTypesInOrder(node->DefProc.Process);
        node->DefProc.VOut = node->DefProc.Process->Process.VOut;
        node->DefProc.ATOMIC = node->DefProc.Process->Process.ATOMIC;
        node->DefProc.U = xxUnused;
        break;

    case kInlineDefProc:
        node->InlineDefProc.Formals->Formals.VIn = node->InlineDefProc.VIn;
        node->InlineDefProc.Formals->Formals.InPrototype = false;
        CheckTypesInOrder(node->InlineDefProc.Formals);
        node->InlineDefProc.Process->Process.VIn = node->InlineDefProc.Formals->Formals.VOut;
        node->InlineDefProc.Process->Process.VS = node->InlineDefProc.VS;
        CheckTypesInOrder(node->InlineDefProc.Process);
        node->InlineDefProc.VOut = node->InlineDefProc.Process->Process.VOut;
        node->InlineDefProc.ATOMIC = node->InlineDefProc.Process->Process.ATOMIC;
        node->InlineDefProc.U = xxUnused;
        break;

    case kPrototypeProc:
        node->PrototypeProc.Formals->Formals.VIn = node->PrototypeProc.VIn;
        node->PrototypeProc.Formals->Formals.InPrototype = true;
        CheckTypesInOrder(node->PrototypeProc.Formals);
        node->PrototypeProc.VOut = node->PrototypeProc.Formals->Formals.VOut;
        node->PrototypeProc.U = xxUnused;
        break;

    case kDefAFunc:
        node->DefAFunc.TypeList->TypeList.VIn = node->DefAFunc.VIn;
        CheckTypesInOrder(node->DefAFunc.TypeList);
        node->DefAFunc.Formals->Formals.VIn = node->DefAFunc.TypeList->TypeList.VOut;
        node->DefAFunc.Formals->Formals.InPrototype = false;
        CheckTypesInOrder(node->DefAFunc.Formals);
        node->DefAFunc.VOut = node->DefAFunc.Formals->Formals.VOut;
        node->DefAFunc.U = xxUnused;
        if (!(CheckForVals(node->DefAFunc.Formals))) {
            Message("All formal parameters of functions must be passed by value", xxError,
                    node->DefAFunc.Pos);
        }
        if (!(CheckFuncType(node->DefAFunc.TypeList))) {
            Message("Function returns invalid type", xxError, node->DefAFunc.Pos);
        }
        break;

    case kDefFunc:
        node->DefFunc.TypeList->TypeList.VIn = node->DefFunc.VIn;
        CheckTypesInOrder(node->DefFunc.TypeList);
        node->DefFunc.Formals->Formals.VIn = node->DefFunc.TypeList->TypeList.VOut;
        node->DefFunc.Formals->Formals.InPrototype = false;
        CheckTypesInOrder(node->DefFunc.Formals);
        node->DefFunc.Valof->Valof.VIn = node->DefFunc.Formals->Formals.VOut;
        node->DefFunc.Valof->Valof.InhType = node->DefFunc.TypeList;
        CheckTypesInOrder(node->DefFunc.Valof);
        node->DefFunc.VOut = node->DefFunc.Valof->Valof.VOut;
        node->DefFunc.ATOMIC = true;
        TypeCheckResults(node->DefFunc.TypeList, node->DefFunc.Valof->Valof.ExprList,
                         node->DefFunc.Pos);
        node->DefFunc.U = xxUnused;
        if (!(CheckForVals(node->DefFunc.Formals))) {
            Message("All formal parameters of functions must be passed by value", xxError,
                    node->DefFunc.Pos);
        }
        if (!(CheckFuncType(node->DefFunc.TypeList))) {
            Message("Function returns invalid type", xxError, node->DefFunc.Pos);
        }
        break;

    case kInlineDefFunc:
        node->InlineDefFunc.TypeList->TypeList.VIn = node->InlineDefFunc.VIn;
        CheckTypesInOrder(node->InlineDefFunc.TypeList);
        node->InlineDefFunc.Formals->Formals.VIn = node->InlineDefFunc.TypeList->TypeList.VOut;
        node->InlineDefFunc.Formals->Formals.InPrototype = false;
        CheckTypesInOrder(node->InlineDefFunc.Formals);
        node->InlineDefFunc.Valof->Valof.VIn = node->InlineDefFunc.Formals->Formals.VOut;
        node->InlineDefFunc.Valof->Valof.InhType = node->InlineDefFunc.TypeList;
        CheckTypesInOrder(node->InlineDefFunc.Valof);
        node->InlineDefFunc.VOut = node->InlineDefFunc.Valof->Valof.VOut;
        node->InlineDefFunc.ATOMIC = true;
        TypeCheckResults(node->InlineDefFunc.TypeList, node->InlineDefFunc.Valof->Valof.ExprList,
                         node->InlineDefFunc.Pos);
        node->InlineDefFunc.U = xxUnused;
        if (!(CheckForVals(node->InlineDefFunc.Formals))) {
            Message("All formal parameters of functions must be passed by value", xxError,
                    node->InlineDefFunc.Pos);
        }
        if (!(CheckFuncType(node->InlineDefFunc.TypeList))) {
            Message("Function returns invalid type", xxError, node->InlineDefFunc.Pos);
        }
        break;

    case kDefIsFunc:
        node->DefIsFunc.TypeList->TypeList.VIn = node->DefIsFunc.VIn;
        CheckTypesInOrder(node->DefIsFunc.TypeList);
        node->DefIsFunc.Formals->Formals.VIn = node->DefIsFunc.TypeList->TypeList.VOut;
        InheritFromType(node->DefIsFunc.TypeList, node->DefIsFunc.ExprList);
        node->DefIsFunc.Formals->Formals.InPrototype = false;
        CheckTypesInOrder(node->DefIsFunc.Formals);
        node->DefIsFunc.ExprList->ExprList.VIn = node->DefIsFunc.Formals->Formals.VOut;
        CheckTypesInOrder(node->DefIsFunc.ExprList);
        node->DefIsFunc.VOut = node->DefIsFunc.ExprList->ExprList.VOut;
        node->DefIsFunc.ATOMIC = true;
        TypeCheckResults(node->DefIsFunc.TypeList, node->DefIsFunc.ExprList, node->DefIsFunc.Pos);
        node->DefIsFunc.U = xxUnused;
        if (!(CheckForVals(node->DefIsFunc.Formals))) {
            Message("All formal parameters of functions must be passed by value", xxError,
                    node->DefIsFunc.Pos);
        }
        if (!(CheckFuncType(node->DefIsFunc.TypeList))) {
            Message("Function returns invalid type", xxError, node->DefIsFunc.Pos);
        }
        break;

    case kInlineDefIsFunc:
        node->InlineDefIsFunc.TypeList->TypeList.VIn = node->InlineDefIsFunc.VIn;
        CheckTypesInOrder(node->InlineDefIsFunc.TypeList);
        node->InlineDefIsFunc.Formals->Formals.VIn = node->InlineDefIsFunc.TypeList->TypeList.VOut;
        InheritFromType(node->InlineDefIsFunc.TypeList, node->InlineDefIsFunc.ExprList);
        node->InlineDefIsFunc.Formals->Formals.InPrototype = false;
        CheckTypesInOrder(node->InlineDefIsFunc.Formals);
        node->InlineDefIsFunc.ExprList->ExprList.VIn = node->InlineDefIsFunc.Formals->Formals.VOut;
        CheckTypesInOrder(node->InlineDefIsFunc.ExprList);
        node->InlineDefIsFunc.VOut = node->InlineDefIsFunc.ExprList->ExprList.VOut;
        node->InlineDefIsFunc.ATOMIC = true;
        TypeCheckResults(node->InlineDefIsFunc.TypeList, node->InlineDefIsFunc.ExprList,
                         node->InlineDefIsFunc.Pos);
        node->InlineDefIsFunc.U = xxUnused;
        if (!(CheckForVals(node->InlineDefIsFunc.Formals))) {
            Message("All formal parameters of functions must be passed by value", xxError,
                    node->InlineDefIsFunc.Pos);
        }
        if (!(CheckFuncType(node->InlineDefIsFunc.TypeList))) {
            Message("Function returns invalid type", xxError, node->InlineDefIsFunc.Pos);
        }
        break;

    case kPrototypeFunc:
        node->PrototypeFunc.TypeList->TypeList.VIn = node->PrototypeFunc.VIn;
        CheckTypesInOrder(node->PrototypeFunc.TypeList);
        node->PrototypeFunc.Formals->Formals.VIn = node->PrototypeFunc.TypeList->TypeList.VOut;
        node->PrototypeFunc.Formals->Formals.InPrototype = false;
        CheckTypesInOrder(node->PrototypeFunc.Formals);
        node->PrototypeFunc.VOut = node->PrototypeFunc.Formals->Formals.VOut;
        node->PrototypeFunc.U = xxUnused;
        if (!(CheckForVals(node->PrototypeFunc.Formals))) {
            Message("All formal parameters of functions must be passed by value", xxError,
                    node->PrototypeFunc.Pos);
        }
        if (!(CheckFuncType(node->PrototypeFunc.TypeList))) {
            Message("Function returns invalid type", xxError, node->PrototypeFunc.Pos);
        }
        break;

    case kNullSpec:
        node->NullSpec.VOut = node->NullSpec.VIn;
        break;

    case kHCode:
        node->HCode.VOut = node->HCode.VIn;
        break;

    case kCallFrame:
        node->CallFrame.VOut = node->CallFrame.VIn;
        break;

    case kParFrame:
        node->ParFrame.VOut = node->ParFrame.VIn;
        break;

    case kFormals:
        node->Formals.VOut = node->Formals.VIn;
        break;

    case kNoFormal:
        node->NoFormal.VOut = node->NoFormal.VIn;
        break;

    case kNoFormals:
        node->NoFormals.VOut = node->NoFormals.VIn;
        break;

    case kAFormal:
        node->AFormal.Next->Formals.VIn = node->AFormal.VIn;
        node->AFormal.Next->Formals.InPrototype = node->AFormal.InPrototype;
        CheckTypesInOrder(node->AFormal.Next);
        node->AFormal.Type->Type.VIn = node->AFormal.Next->Formals.VOut;
        CheckTypesInOrder(node->AFormal.Type);
        node->AFormal.VOut = node->AFormal.Type->Type.VOut;
        CheckTypesInOrder(node->AFormal.By);

        if (node->AFormal.InPrototype) {
            if (MakeIdent("out", 3) == Symbol(node->AFormal.Sym).Id)
                node->AFormal.U = xxOutput;
            if (MakeIdent("in", 2) == Symbol(node->AFormal.Sym).Id)
                node->AFormal.U = xxInput;
        } else
            node->AFormal.U = xxUnused;

        break;

    case kReplicator:
        node->Replicator.From->Expr.VIn = node->Replicator.VIn;
        node->Replicator.From->Expr.InhType = mInt();
        CheckTypesInOrder(node->Replicator.From);
        node->Replicator.For->Expr.VIn = node->Replicator.From->Expr.VOut;
        node->Replicator.For->Expr.InhType = mInt();
        CheckTypesInOrder(node->Replicator.For);
        if (!(Tree_IsType(node->Replicator.For->Expr.SynType, kInt))) {
            Message("Replicator FOR expression not of type INT", xxError,
                    node->Replicator.For->Expr.Pos);
        }
        node->Replicator.VOut = node->Replicator.For->Expr.VOut;
        if (!(Tree_IsType(node->Replicator.From->Expr.SynType, kInt))) {
            Message("Replicator FROM expression not of type INT", xxError,
                    node->Replicator.From->Expr.Pos);
        }
        break;

    case kATagPro:
        CheckTypesInOrder(node->ATagPro.SeqProList);
        CheckTypesInOrder(node->ATagPro.Next);
        break;

    case kAnId:
        CheckTypesInOrder(node->AnId.Next);
        node->AnId.U = xxUnused;
        break;

    case kType:
        node->Type.VOut = node->Type.VIn;
        break;

    case kArray:
        node->Array.Expr->Expr.VIn = node->Array.VIn;
        node->Array.Expr->Expr.InhType = mInt();
        CheckTypesInOrder(node->Array.Expr);
        node->Array.Type->Type.VIn = node->Array.Expr->Expr.VOut;
        CheckTypesInOrder(node->Array.Type);
        node->Array.VOut = node->Array.Type->Type.VOut;
        break;

    case kUserArray:
        node->UserArray.Expr->Expr.VIn = node->UserArray.VIn;
        node->UserArray.Expr->Expr.InhType = mInt();
        CheckTypesInOrder(node->UserArray.Expr);
        node->UserArray.Type->Type.VIn = node->UserArray.Expr->Expr.VOut;
        CheckTypesInOrder(node->UserArray.Type);
        node->UserArray.VOut = node->UserArray.Type->Type.VOut;
        break;

    case kChan:
        node->Chan.VOut = node->Chan.VIn;
        CheckTypesInOrder(node->Chan.Protocol);
        break;

    case kTimer:
        node->Timer.VOut = node->Timer.VIn;
        break;

    case kUntyped:
        node->Untyped.VOut = node->Untyped.VIn;
        break;

    case kUntypedByte:
        node->UntypedByte.VOut = node->UntypedByte.VIn;
        break;

    case kUntypedReal:
        node->UntypedReal.VOut = node->UntypedReal.VIn;
        break;

    case kUntypedInteger:
        node->UntypedInteger.VOut = node->UntypedInteger.VIn;
        break;

    case kUntypedInt:
        node->UntypedInt.VOut = node->UntypedInt.VIn;
        break;

    case kUntypedHex:
        node->UntypedHex.VOut = node->UntypedHex.VIn;
        break;

    case kPrimitive:
        node->Primitive.VOut = node->Primitive.VIn;
        break;

    case kNumeric:
        node->Numeric.VOut = node->Numeric.VIn;
        break;

    case kInteger:
        node->Integer.VOut = node->Integer.VIn;
        break;

    case kInt:
        node->Int.VOut = node->Int.VIn;
        break;

    case kUserInt:
        node->UserInt.VOut = node->UserInt.VIn;
        break;

    case kInt16:
        node->Int16.VOut = node->Int16.VIn;
        break;

    case kUserInt16:
        node->UserInt16.VOut = node->UserInt16.VIn;
        break;

    case kInt32:
        node->Int32.VOut = node->Int32.VIn;
        break;

    case kUserInt32:
        node->UserInt32.VOut = node->UserInt32.VIn;
        break;

    case kInt64:
        node->Int64.VOut = node->Int64.VIn;
        break;

    case kUserInt64:
        node->UserInt64.VOut = node->UserInt64.VIn;
        break;

    case kReal:
        node->Real.VOut = node->Real.VIn;
        break;

    case kReal32:
        node->Real32.VOut = node->Real32.VIn;
        break;

    case kUserReal32:
        node->UserReal32.VOut = node->UserReal32.VIn;
        break;

    case kReal64:
        node->Real64.VOut = node->Real64.VIn;
        break;

    case kUserReal64:
        node->UserReal64.VOut = node->UserReal64.VIn;
        break;

    case kByte:
        node->Byte.VOut = node->Byte.VIn;
        break;

    case kUserByte:
        node->UserByte.VOut = node->UserByte.VIn;
        break;

    case kBool:
        node->Bool.VOut = node->Bool.VIn;
        break;

    case kUserBool:
        node->UserBool.VOut = node->UserBool.VIn;
        break;

    case kUserStructTypes:
        node->UserStructTypes.VOut = node->UserStructTypes.VIn;
        CheckTypesInOrder(node->UserStructTypes.FieldList);
        break;

    case kUserDataTypes:
        node->UserDataTypes.VOut = node->UserDataTypes.VIn;
        CheckTypesInOrder(node->UserDataTypes.FieldList);
        break;

    case kUserRecord:
        node->UserRecord.VOut = node->UserRecord.VIn;
        CheckTypesInOrder(node->UserRecord.FieldList);
        break;

    case kUserPackedRecord:
        node->UserPackedRecord.VOut = node->UserPackedRecord.VIn;
        CheckTypesInOrder(node->UserPackedRecord.FieldList);
        break;

    case kUserUnion:
        node->UserUnion.VOut = node->UserUnion.VIn;
        CheckTypesInOrder(node->UserUnion.FieldList);
        break;

    case kUserChanRecord:
        node->UserChanRecord.VOut = node->UserChanRecord.VIn;
        CheckTypesInOrder(node->UserChanRecord.FieldList);
        break;

    case kTypeList:
        node->TypeList.VOut = node->TypeList.VIn;
        break;

    case kNoType:
        node->NoType.VOut = node->NoType.VIn;
        break;

    case kAType:
        node->AType.Next->TypeList.VIn = node->AType.VIn;
        CheckTypesInOrder(node->AType.Next);
        node->AType.Type->Type.VIn = node->AType.Next->TypeList.VOut;
        CheckTypesInOrder(node->AType.Type);
        node->AType.VOut = node->AType.Type->Type.VOut;
        break;

    case kAField:
        node->AField.Type->Type.VIn = 0;
        CheckTypesInOrder(node->AField.Type);
        CheckTypesInOrder(node->AField.Next);
        break;

    case kNamed:
        if (!(Tree_IsType(SymbolKind(node->Named.Sym), kDefAPro))) {
            Message("Channel protocol not declared as a protocol", xxError, node->Named.Pos);
        }
        break;

    case kSimple:
        if (!((!IsChanOrTimerType(node->Simple.Type)))) {
            Message("CHAN and TIMER cannot be part of PROTOCOL", xxError, node->Simple.Pos);
        }
        node->Simple.Type->Type.VIn = 0;
        CheckTypesInOrder(node->Simple.Type);
        break;

    case kCounted:
        node->Counted.Length->Type.VIn = 0;
        CheckTypesInOrder(node->Counted.Length);
        node->Counted.Type->Type.VIn = node->Counted.Length->Type.VOut;
        CheckTypesInOrder(node->Counted.Type);
        break;

    case kASeqPro:
        CheckTypesInOrder(node->ASeqPro.Next);
        CheckTypesInOrder(node->ASeqPro.Protocol);
        break;

    case kExpr:
        node->Expr.VOut = node->Expr.VIn;
        node->Expr.SynType = NoTree;
        node->Expr.C = false;
        node->Expr.CV.Number = 0;
        break;

    case kBinary:
        node->Binary.Lop->Expr.VIn = node->Binary.VIn;

        node->Binary.Lop->Expr.InhType =
            ((Tree_IsType(node->Binary.Op, kRelOp)) ? DefaultType(node) : node->Binary.InhType);
        CheckTypesInOrder(node->Binary.Lop);
        node->Binary.Rop->Expr.VIn = node->Binary.Lop->Expr.VOut;

        node->Binary.Rop->Expr.InhType =
            ((Tree_IsType(node->Binary.Op, kShiftOp))
                 ? mInt()
                 : ((Tree_IsType(node->Binary.Op, kRelOp)) ? DefaultType(node)
                                                           : node->Binary.InhType));
        CheckTypesInOrder(node->Binary.Rop);
        node->Binary.VOut = node->Binary.Rop->Expr.VOut;
        CheckTypesInOrder(node->Binary.Op);
        node->Binary.SynType = TypeBinary(node->Binary.Lop->Expr.SynType, node->Binary.Op,
                                          node->Binary.Rop->Expr.SynType, node->Binary.Pos);
        node->Binary.C = node->Binary.Lop->Expr.C && node->Binary.Rop->Expr.C &&
                         CheckEvalBiOp(node->Binary.Op, node->Binary.SynType);
        if (node->Binary.C)
            node->Binary.CV =
                EvalBiExpr(node->Binary.Pos, node->Binary.Lop->Expr.SynType,
                           node->Binary.Lop->Expr.CV, node->Binary.Op, node->Binary.Rop->Expr.CV);
        else
            node->Binary.CV.Number = 0;
        break;

    case kUnary:
        node->Unary.Expr->Expr.VIn = node->Unary.VIn;
        node->Unary.Expr->Expr.InhType = node->Unary.InhType;
        CheckTypesInOrder(node->Unary.Expr);
        node->Unary.VOut = node->Unary.Expr->Expr.VOut;
        CheckTypesInOrder(node->Unary.Op);
        node->Unary.SynType =
            TypeUnary(node->Unary.Op, node->Unary.Expr->Expr.SynType, node->Unary.Pos);
        node->Unary.C =
            CheckEvalUniOp(ExprType(node->Unary.Expr), node->Unary.Op, node->Unary.Expr);
        if (node->Unary.C)
            node->Unary.CV =
                EvalUniExpr(ExprType(node->Unary.Expr), node->Unary.Op, node->Unary.Expr);
        else
            node->Unary.CV.Number = 0;
        break;

    case kConst:
        node->Const.Type->Type.VIn = node->Const.VIn;
        CheckTypesInOrder(node->Const.Type);
        node->Const.VOut = node->Const.Type->Type.VOut;
        node->Const.SynType = InheritLhsType(node->Const.Type, node->Const.InhType);
        if (!((!Tree_IsType(node->Const.Type, kUntypedReal) ||
               Tree_IsType(node->Const.SynType, kReal)))) {
            Message("Implied type of real constant not a real data type", xxError, node->Const.Pos);
        }
        node->Const.C = true;

        if (Tree_IsType(node->Const.Type, kUntypedInteger)) {
            node->Const.CV =
                CheckConst(node->Const.Pos, node->Const.SynType, node->Const.Value.Number,
                           Tree_IsType(node->Const.Type, kUntypedHex));
        } else {
            node->Const.CV = node->Const.Value;
        }

        break;

    case kValof:
        node->Valof.SpecList->SpecList.VS = node->Valof.VS;
        node->Valof.SpecList->SpecList.VIn = node->Valof.VIn;
        CheckTypesInOrder(node->Valof.SpecList);
        node->Valof.Process->Process.VIn = node->Valof.SpecList->SpecList.VOut;
        InheritFromType(node->Valof.InhType, node->Valof.ExprList);
        node->Valof.Process->Process.VS = node->Valof.VS;
        CheckTypesInOrder(node->Valof.Process);
        node->Valof.ExprList->ExprList.VIn = node->Valof.Process->Process.VOut;
        CheckTypesInOrder(node->Valof.ExprList);
        node->Valof.VOut = node->Valof.ExprList->ExprList.VOut;
        if (!((node->Valof.Process->Process.ATOMIC))) {
            Message("Function process must be atomic", xxError, node->Valof.Pos);
        }
        node->Valof.SynType = TypeExprList(node->Valof.ExprList);
        node->Valof.C = node->Valof.ExprList->ExprList.C && (CountExprs(node->Valof.ExprList) == 1);
        if (node->Valof.C)
            node->Valof.CV = node->Valof.ExprList->AnExpr.Expr->Expr.CV;
        break;

    case kFuncCall:
        InheritFromFormals(SymbolKind(node->FuncCall.Sym), node->FuncCall.ExprList);
        node->FuncCall.ExprList->ExprList.VIn = node->FuncCall.VIn;
        CheckTypesInOrder(node->FuncCall.ExprList);
        node->FuncCall.VOut = node->FuncCall.ExprList->ExprList.VOut;
        if (!(Tree_IsType(SymbolKind(node->FuncCall.Sym), kDefAFunc))) {
            Message("Not declared as a Function", xxError, node->FuncCall.Pos);
        }
        TypeCheckParameters(SymbolKind(node->FuncCall.Sym)->DefAFunc.Formals,
                            node->FuncCall.ExprList, node->FuncCall.Pos, 0);
        if (!((node->FuncCall.Depth > 0))) {
            Message("Only inline functions can be called at outermost scope", xxError,
                    node->FuncCall.Pos);
        }
        SymbolKind(node->FuncCall.Sym)->DefAFunc.U = xxUsed;
        ;

        node->FuncCall.SynType = StripTypeList(SymbolType(node->FuncCall.Sym));
        node->FuncCall.C = false;
        node->FuncCall.CV.Number = 0;
        break;

    case kElementalExpr:
        node->ElementalExpr.Elemental->Elemental.VIn = node->ElementalExpr.VIn;
        node->ElementalExpr.Elemental->Elemental.U = xxUsed;
        node->ElementalExpr.Elemental =
            TransformUserLiterals(node->ElementalExpr.InhType, node->ElementalExpr.Elemental);
        node->ElementalExpr.Elemental->Elemental.InhType = node->ElementalExpr.InhType;
        CheckTypesInOrder(node->ElementalExpr.Elemental);
        node->ElementalExpr.VOut = node->ElementalExpr.Elemental->Elemental.VOut;
        node->ElementalExpr.Elemental = ReduceElemental(node->ElementalExpr.Elemental);
        ;
        node->ElementalExpr.SynType = node->ElementalExpr.Elemental->Elemental.SynType;
        node->ElementalExpr.C = node->ElementalExpr.Elemental->Elemental.C;
        node->ElementalExpr.CV = node->ElementalExpr.Elemental->Elemental.CV;
        break;

    case kDefault:
        node->Default.VOut = node->Default.VIn;
        node->Default.SynType = NoTree;
        node->Default.C = false;
        node->Default.CV.Number = 0;
        break;

    case kConvert:
        node->Convert.Type->Type.VIn = node->Convert.VIn;
        CheckTypesInOrder(node->Convert.Type);
        node->Convert.Expr->Expr.VIn = node->Convert.Type->Type.VOut;
        node->Convert.Expr->Expr.InhType = DefaultType(node->Convert.Expr);
        CheckTypesInOrder(node->Convert.Expr);
        node->Convert.VOut = node->Convert.Expr->Expr.VOut;
        if (!(!(Tree_IsType(node->Convert.Type, kReal64) &&
                Tree_IsType(node->Convert.Expr->Expr.SynType, kReal)))) {
            ;
        } else if (!(!(Tree_IsType(node->Convert.Type, kReal32) &&
                       Tree_IsType(node->Convert.Expr->Expr.SynType, kReal32)))) {
            ;
        } else if (!((Tree_IsType(node->Convert.Type, kPrimitive) &&
                      (!Tree_IsType(node->Convert.Type, kReal))))) {
            Message("Attempted conversion to type other than integer, boolean or byte", xxError,
                    node->Convert.Pos);
        } else if (!((Tree_IsType(node->Convert.Expr->Expr.SynType, kPrimitive) &&
                      (!Tree_IsType(node->Convert.Expr->Expr.SynType, kReal))))) {
            Message("Attempted conversion from type other than Integer, BOOL or BYTE", xxError,
                    node->Convert.Expr->Expr.Pos);
        }
        node->Convert.SynType = node->Convert.Type;
        node->Convert.C = node->Convert.Expr->Expr.C && CheckConstConvert(node->Convert.Type);
        if (node->Convert.C)
            node->Convert.CV =
                EvalConstConvert(node->Convert.Pos, node->Convert.Type, node->Convert.Expr);
        else
            node->Convert.CV.Number = 0;
        break;

    case kRound:
        node->Round.Type->Type.VIn = node->Round.VIn;
        CheckTypesInOrder(node->Round.Type);
        node->Round.Expr->Expr.VIn = node->Round.Type->Type.VOut;
        node->Round.Expr->Expr.InhType = DefaultType(node->Round.Expr);
        CheckTypesInOrder(node->Round.Expr);
        node->Round.VOut = node->Round.Expr->Expr.VOut;
        if (!(IsComputableType(node->Round.Type) || Tree_IsType(node->Round.Type, kReal))) {
            Message("Attempted ROUND to non-numeric type", xxError, node->Round.Pos);
        } else if (!(IsComputableType(node->Round.Expr->Expr.SynType) ||
                     Tree_IsType(node->Round.Expr->Expr.SynType, kReal))) {
            Message("Attempted ROUND of non-numeric type", xxError, node->Round.Expr->Expr.Pos);
        } else if (!(Tree_IsType(node->Round.Type, kReal) ||
                     Tree_IsType(node->Round.Expr->Expr.SynType, kReal))) {
            Message("Attempted ROUND without involving real type", xxError, node->Round.Pos);
        }
        node->Round.SynType = node->Round.Type;
        node->Round.C = node->Round.Expr->Expr.C &&
                        CheckConstRoundTrunc(node->Round.Type, ExprType(node->Round.Expr));
        if (node->Round.C)
            node->Round.CV = EvalConstRound(node->Round.Pos, node->Round.Type,
                                            ExprType(node->Round.Expr), node->Round.Expr->Expr.CV);
        else
            node->Round.CV.Number = 0;
        break;

    case kTrunc:
        node->Trunc.Type->Type.VIn = node->Trunc.VIn;
        CheckTypesInOrder(node->Trunc.Type);
        node->Trunc.Expr->Expr.VIn = node->Trunc.Type->Type.VOut;
        node->Trunc.Expr->Expr.InhType = DefaultType(node->Trunc.Expr);
        CheckTypesInOrder(node->Trunc.Expr);
        node->Trunc.VOut = node->Trunc.Expr->Expr.VOut;
        if (!(IsComputableType(node->Trunc.Type) || Tree_IsType(node->Trunc.Type, kReal))) {
            Message("Attempted TRUNC to non-numeric type", xxError, node->Trunc.Pos);
        } else if (!(IsComputableType(node->Trunc.Expr->Expr.SynType) ||
                     Tree_IsType(node->Trunc.Expr->Expr.SynType, kReal))) {
            Message("Attempted TRUNC of non-numeric type", xxError, node->Trunc.Expr->Expr.Pos);
        } else if (!(Tree_IsType(node->Trunc.Type, kReal) ||
                     Tree_IsType(node->Trunc.Expr->Expr.SynType, kReal))) {
            Message("Attempted TRUNC without involving real type", xxError, node->Trunc.Pos);
        }
        node->Trunc.SynType = node->Trunc.Type;
        node->Trunc.C = node->Trunc.Expr->Expr.C &&
                        CheckConstRoundTrunc(node->Trunc.Type, ExprType(node->Trunc.Expr));
        if (node->Trunc.C)
            node->Trunc.CV = EvalConstTrunc(node->Trunc.Pos, node->Trunc.Type,
                                            ExprType(node->Trunc.Expr), node->Trunc.Expr->Expr.CV);
        else
            node->Trunc.CV.Number = 0;
        break;

    case kMostPos:
        node->MostPos.Type->Type.VIn = node->MostPos.VIn;
        CheckTypesInOrder(node->MostPos.Type);
        node->MostPos.VOut = node->MostPos.Type->Type.VOut;
        if (!(IsComputableType(node->MostPos.Type))) {
            Message("MOSTPOS can only be applied to integer types", xxError, node->MostPos.Pos);
        }
        node->MostPos.SynType = node->MostPos.Type;
        node->MostPos.C = IsComputableType(node->MostPos.Type);
        if (node->MostPos.C)
            node->MostPos.CV.Number = EvalMostPos(node->MostPos.Type);
        break;

    case kMostNeg:
        node->MostNeg.Type->Type.VIn = node->MostNeg.VIn;
        CheckTypesInOrder(node->MostNeg.Type);
        node->MostNeg.VOut = node->MostNeg.Type->Type.VOut;
        if (!(IsComputableType(node->MostNeg.Type))) {
            Message("MOSTNEG can only be applied to integer types", xxError, node->MostNeg.Pos);
        }
        node->MostNeg.SynType = node->MostNeg.Type;
        node->MostNeg.C = IsComputableType(node->MostNeg.Type);
        if (node->MostNeg.C)
            node->MostNeg.CV.Number = EvalMostNeg(node->MostNeg.Type);
        break;

    case kCountArray:
        node->CountArray.Length->Expr.VIn = node->CountArray.VIn;

        CheckTypesInOrder(node->CountArray.Length);
        node->CountArray.Expr->Expr.VIn = node->CountArray.Length->Expr.VOut;
        node->CountArray.Expr->Expr.InhType = node->CountArray.InhType;
        CheckTypesInOrder(node->CountArray.Expr);
        node->CountArray.VOut = node->CountArray.Expr->Expr.VOut;
        node->CountArray.SynType = NoTree;
        node->CountArray.C = false;
        node->CountArray.CV.Number = 0;
        break;

    case kUnBound:
        node->UnBound.VOut = node->UnBound.VIn;
        node->UnBound.SynType = NoTree;
        node->UnBound.C = false;
        node->UnBound.CV.Number = 0;
        break;

    case kBytesIn:
        node->BytesIn.VOut = node->BytesIn.VIn;
        node->BytesIn.SynType = mInt();
        node->BytesIn.C = false;
        node->BytesIn.CV.Number = 0;
        break;

    case kBytesInType:
        node->BytesInType.Type->Type.VIn = node->BytesInType.VIn;
        CheckTypesInOrder(node->BytesInType.Type);
        node->BytesInType.VOut = node->BytesInType.Type->Type.VOut;
        node->BytesInType.SynType = mInt();
        node->BytesInType.C = CheckValidDeclType(node->BytesInType.Type);
        if (node->BytesInType.C)
            node->BytesInType.CV.Number = CalcTypeSize(node->BytesInType.Type);
        break;

    case kBytesInExpr:
        node->BytesInExpr.Expr->Expr.VIn = node->BytesInExpr.VIn;
        node->BytesInExpr.Expr->Expr.InhType = node->BytesInExpr.InhType;
        CheckTypesInOrder(node->BytesInExpr.Expr);
        node->BytesInExpr.VOut = node->BytesInExpr.Expr->Expr.VOut;
        node->BytesInExpr.SynType = mInt();
        node->BytesInExpr.C = CheckValidDeclType(node->BytesInExpr.Expr->Expr.SynType);
        if (node->BytesInExpr.C)
            node->BytesInExpr.CV.Number = CalcTypeSize(node->BytesInExpr.Expr->Expr.SynType);
        break;

    case kSizeOf:
        node->SizeOf.Type->Type.VIn = node->SizeOf.VIn;
        CheckTypesInOrder(node->SizeOf.Type);
        node->SizeOf.VOut = node->SizeOf.Type->Type.VOut;
        if (!(IsArrayType(node->SizeOf.Type))) {
            Message("Can only apply SIZE operator to array types", xxError, node->SizeOf.Pos);
        }
        node->SizeOf.SynType = mInt();
        node->SizeOf.C =
            (IsArrayType(node->SizeOf.Type) && IsConstExpr(node->SizeOf.Type->Array.Expr));
        if (node->SizeOf.C)
            node->SizeOf.CV.Number = ValConstInt(node->SizeOf.Type->Array.Expr);
        else
            node->SizeOf.CV.Number = 0;
        break;

    case kOffsetOf:
        node->OffsetOf.Type->Type.VIn = node->OffsetOf.VIn;
        CheckTypesInOrder(node->OffsetOf.Type);
        node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.VIn = node->OffsetOf.Type->Type.VOut;
        node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.U = xxUsed;
        node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.InhType = node->OffsetOf.InhType;
        CheckTypesInOrder(node->OffsetOf.UnmappedIdentifier);
        node->OffsetOf.VOut = node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.VOut;
        if (!((node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.Sym != NoSymbol))) {
            Message("Invalid parameters to OFFSETOF operator", xxError, node->OffsetOf.Pos);
        }
        node->OffsetOf.SynType = mInt();
        node->OffsetOf.C = (node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.Sym != NoSymbol);
        if (node->OffsetOf.C)
            node->OffsetOf.CV.Number =
                CalcOffset(node->OffsetOf.Type,
                           SymbolKind(node->OffsetOf.UnmappedIdentifier->UnmappedIdentifier.Sym));
        else
            node->OffsetOf.CV.Number = 0;
        break;

    case kStringElement:
        node->StringElement.VOut = node->StringElement.VIn;
        node->StringElement.SynType = NoTree;
        node->StringElement.C = false;
        node->StringElement.CA = NoConstArray;
        node->StringElement.CV.Number = 0;
        break;

    case kString:
        node->String.Type->Type.VIn = node->String.VIn;
        CheckTypesInOrder(node->String.Type);
        node->String.VOut = node->String.Type->Type.VOut;
        node->String.SynType =
            TypeString(LengthSt(node->String.Value),
                       InheritLhsType(node->String.Type, node->String.InhType), node->String.Pos);
        node->String.C = true;
        if (node->String.C)
            node->String.CA = ConstArrayFromString(node->String.SynType, node->String.Value);
        else
            node->String.CA = NoConstArray;
        node->String.CV.Number = 0;
        break;

    case kStringSubscript:
        node->StringSubscript.Next->StringElement.VIn = node->StringSubscript.VIn;
        node->StringSubscript.Next->StringElement.InhType = node->StringSubscript.InhType;
        CheckTypesInOrder(node->StringSubscript.Next);
        node->StringSubscript.Expr->Expr.VIn = node->StringSubscript.Next->StringElement.VOut;
        node->StringSubscript.Expr->Expr.InhType = mInt();
        CheckTypesInOrder(node->StringSubscript.Expr);
        node->StringSubscript.VOut = node->StringSubscript.Expr->Expr.VOut;
        node->StringSubscript.SynType = TypeSubscript(
            node->StringSubscript.Expr, node->StringSubscript.Next->StringElement.SynType, NoTree,
            node->StringSubscript.Pos);
        node->StringSubscript.C =
            node->StringSubscript.Next->StringElement.C && node->StringSubscript.Expr->Expr.C;
        node->StringSubscript.CA = NoConstArray;
        if (node->StringSubscript.C && !IsArrayType(node->StringSubscript.SynType))
            node->StringSubscript.CV = EvalConstSubscript(
                node->StringSubscript.SynType, ValConstInt(node->StringSubscript.Expr),
                node->StringSubscript.Next->StringElement.CA);
        break;

    case kStringRange:
        node->StringRange.Next->StringElement.VIn = node->StringRange.VIn;
        node->StringRange.Next->StringElement.InhType = node->StringRange.InhType;
        CheckTypesInOrder(node->StringRange.Next);
        node->StringRange.From->Expr.VIn = node->StringRange.Next->StringElement.VOut;
        node->StringRange.From->Expr.InhType = mInt();
        CheckTypesInOrder(node->StringRange.From);
        node->StringRange.For->Expr.VIn = node->StringRange.From->Expr.VOut;
        node->StringRange.For->Expr.InhType = mInt();
        CheckTypesInOrder(node->StringRange.For);
        node->StringRange.VOut = node->StringRange.For->Expr.VOut;
        if (!(Tree_IsType(node->StringRange.From->Expr.SynType, kInt))) {
            Message("String range FROM expression not of type INT", xxError, node->StringRange.Pos);
        }
        if (!(Tree_IsType(node->StringRange.For->Expr.SynType, kInt))) {
            Message("String range FOR expression not of type INT", xxError, node->StringRange.Pos);
        }

        node->StringRange.SynType =
            TypeRange(node->StringRange.From, node->StringRange.For,
                      node->StringRange.Next->StringElement.SynType, node->StringRange.Pos);
        node->StringRange.C = node->StringRange.Next->StringElement.C &&
                              node->StringRange.From->Expr.C && node->StringRange.For->Expr.C;
        if (node->StringRange.C)
            node->StringRange.CA =
                RangeConstArray(node->StringRange.SynType, node->StringRange.Next->StringElement.CA,
                                ValConstInt(node->StringRange.From));
        else
            node->StringRange.CA = NoConstArray;
        node->StringRange.CV.Number = 0;
        break;

    case kElemental:
        node->Elemental.VOut = node->Elemental.VIn;
        node->Elemental.C = false;
        node->Elemental.SynType = NoTree;
        node->Elemental.CA = NoConstArray;
        node->Elemental.CV.Number = 0;
        node->Elemental.W = true;
        break;

    case kTableElement:
        node->TableElement.VOut = node->TableElement.VIn;
        node->TableElement.C = false;
        node->TableElement.SynType = NoTree;
        node->TableElement.CA = NoConstArray;
        node->TableElement.CV.Number = 0;
        node->TableElement.W = true;
        break;

    case kTable:
        InheritFromTable(node->Table.InhType, node->Table.ExprList);
        node->Table.ExprList->ExprList.VIn = node->Table.VIn;
        CheckTypesInOrder(node->Table.ExprList);
        node->Table.VOut = node->Table.ExprList->ExprList.VOut;
        node->Table.C = node->Table.ExprList->ExprList.C;
        node->Table.SynType = TypeTable(
            node->Table.ExprList, node->Table.ExprList->ExprList.SynType, node->Table.InhType);
        if (node->Table.C)
            node->Table.CA = ConstArrayFromExprList(node->Table.SynType, node->Table.ExprList);
        else
            node->Table.CA = NoConstArray;
        node->Table.CV.Number = 0;
        node->Table.W = CheckWritableExprList(node->Table.ExprList);
        break;

    case kUserLiteral:
        InheritFromTable(node->UserLiteral.InhType, node->UserLiteral.ExprList);
        node->UserLiteral.ExprList->ExprList.VIn = node->UserLiteral.VIn;
        CheckTypesInOrder(node->UserLiteral.ExprList);
        node->UserLiteral.Type->Type.VIn = node->UserLiteral.ExprList->ExprList.VOut;
        CheckTypesInOrder(node->UserLiteral.Type);
        node->UserLiteral.VOut = node->UserLiteral.Type->Type.VOut;
        node->UserLiteral.C = node->UserLiteral.ExprList->ExprList.C;
        node->UserLiteral.SynType = node->UserLiteral.Type;
        if (node->UserLiteral.C)
            node->UserLiteral.CA =
                ConstArrayFromExprList(node->UserLiteral.SynType, node->UserLiteral.ExprList);
        else
            node->UserLiteral.CA = NoConstArray;
        node->UserLiteral.CV.Number = 0;
        node->UserLiteral.W = CheckWritableExprList(node->UserLiteral.ExprList);
        break;

    case kTableExpr:
        node->TableExpr.Expr->Expr.VIn = node->TableExpr.VIn;
        node->TableExpr.Expr->Expr.InhType = node->TableExpr.InhType;
        CheckTypesInOrder(node->TableExpr.Expr);
        node->TableExpr.VOut = node->TableExpr.Expr->Expr.VOut;
        node->TableExpr.C = node->TableExpr.Expr->Expr.C;
        node->TableExpr.SynType = node->TableExpr.Expr->Expr.SynType;
        if (node->TableExpr.C)
            Message("Constant TableExpr not implemented", xxError, node->TableExpr.Pos);
        node->TableExpr.CV.Number = 0;
        node->TableExpr.W = false;
        break;

    case kTableSubscript:
        node->TableSubscript.Next->TableElement.VIn = node->TableSubscript.VIn;
        node->TableSubscript.Next->TableElement.U = node->TableSubscript.U;
        node->TableSubscript.Next->TableElement.InhType = node->TableSubscript.InhType;
        CheckTypesInOrder(node->TableSubscript.Next);
        node->TableSubscript.Expr->Expr.VIn = node->TableSubscript.Next->TableElement.VOut;
        node->TableSubscript.Expr->Expr.InhType = mInt();
        CheckTypesInOrder(node->TableSubscript.Expr);
        node->TableSubscript.VOut = node->TableSubscript.Expr->Expr.VOut;
        node->TableSubscript.C =
            node->TableSubscript.Next->TableElement.C && node->TableSubscript.Expr->Expr.C;
        node->TableSubscript.SynType = TypeSubscript(
            node->TableSubscript.Expr, node->TableSubscript.Next->TableElement.SynType,
            ExprFieldList(node->TableSubscript.Expr), node->TableSubscript.Expr->Expr.Pos);
        if (node->TableSubscript.C)
            node->TableSubscript.CA = SubscriptConstArray(
                node->TableSubscript.SynType, node->TableSubscript.Next->TableElement.CA,
                node->TableSubscript.Expr, node->TableSubscript.Next->TableElement.SynType);
        else
            node->TableSubscript.CA = NoConstArray;
        if (node->TableSubscript.C && !IsArrayType(node->TableSubscript.SynType))
            node->TableSubscript.CV = EvalConstSubscript(
                node->TableSubscript.SynType, ValConstInt(node->TableSubscript.Expr),
                node->TableSubscript.Next->TableElement.CA);
        node->TableSubscript.W = node->TableSubscript.Next->TableElement.W;
        break;

    case kTableRange:
        node->TableRange.Next->TableElement.VIn = node->TableRange.VIn;
        node->TableRange.Next->TableElement.U = node->TableRange.U;
        node->TableRange.Next->TableElement.InhType = node->TableRange.InhType;
        CheckTypesInOrder(node->TableRange.Next);
        node->TableRange.From->Expr.VIn = node->TableRange.Next->TableElement.VOut;
        node->TableRange.From->Expr.InhType = mInt();
        CheckTypesInOrder(node->TableRange.From);
        node->TableRange.For->Expr.VIn = node->TableRange.From->Expr.VOut;
        node->TableRange.For->Expr.InhType = mInt();
        CheckTypesInOrder(node->TableRange.For);
        node->TableRange.VOut = node->TableRange.For->Expr.VOut;
        if (!(Tree_IsType(node->TableRange.From->Expr.SynType, kInt))) {
            Message("Table range FROM expression not of type INT", xxError, node->TableRange.Pos);
        }
        if (!(Tree_IsType(node->TableRange.For->Expr.SynType, kInt))) {
            Message("Table range FOR expression not of type INT", xxError, node->TableRange.Pos);
        }
        node->TableRange.C = node->TableRange.Next->TableElement.C &&
                             node->TableRange.From->Expr.C && node->TableRange.For->Expr.C;

        node->TableRange.SynType =
            TypeRange(node->TableRange.From, node->TableRange.For,
                      node->TableRange.Next->TableElement.SynType, node->TableRange.Pos);
        if (node->TableRange.C)
            node->TableRange.CA =
                RangeConstArray(node->TableRange.SynType, node->TableRange.Next->TableElement.CA,
                                ValConstInt(node->TableRange.From));
        else
            node->TableRange.CA = NoConstArray;
        node->TableRange.CV.Number = 0;
        node->TableRange.W = node->TableRange.Next->TableElement.W;
        break;

    case kElement:
        node->Element.VOut = node->Element.VIn;
        node->Element.C = false;
        node->Element.SynType = NoTree;
        node->Element.CA = NoConstArray;
        node->Element.CV.Number = 0;
        node->Element.W = true;
        break;

    case kIdentifier:
        node->Identifier.VOut = node->Identifier.VIn;
        UpdateElementalUsage(node, node->Identifier.U);
        node->Identifier.C = CheckConstId(SymbolKind(node->Identifier.Sym));
        node->Identifier.SynType = ((Tree_IsType(SymbolKind(node->Identifier.Sym), kAField))
                                        ? mInt()
                                        : SymbolType(node->Identifier.Sym));
        if (node->Identifier.C && !IsScalarType(node->Identifier.SynType))
            node->Identifier.CA =
                ConstArrayFromDecl(node->Identifier.SynType, SymbolKind(node->Identifier.Sym));
        else
            node->Identifier.CA = NoConstArray;
        if (node->Identifier.C)
            node->Identifier.CV = EvalConstId(SymbolKind(node->Identifier.Sym));
        else
            node->Identifier.CV.Number = 0;
        node->Identifier.W = CheckWritable(SymbolKind(node->Identifier.Sym));
        break;

    case kUnmappedIdentifier:
        node->UnmappedIdentifier.VOut = node->UnmappedIdentifier.VIn;
        UpdateElementalUsage(node, node->UnmappedIdentifier.U);
        node->UnmappedIdentifier.C = CheckConstId(SymbolKind(node->UnmappedIdentifier.Sym));
        node->UnmappedIdentifier.SynType =
            ((Tree_IsType(SymbolKind(node->UnmappedIdentifier.Sym), kAField))
                 ? mInt()
                 : SymbolType(node->UnmappedIdentifier.Sym));
        if (node->UnmappedIdentifier.C && !IsScalarType(node->UnmappedIdentifier.SynType))
            node->UnmappedIdentifier.CA = ConstArrayFromDecl(
                node->UnmappedIdentifier.SynType, SymbolKind(node->UnmappedIdentifier.Sym));
        else
            node->UnmappedIdentifier.CA = NoConstArray;
        if (node->UnmappedIdentifier.C)
            node->UnmappedIdentifier.CV = EvalConstId(SymbolKind(node->UnmappedIdentifier.Sym));
        else
            node->UnmappedIdentifier.CV.Number = 0;
        node->UnmappedIdentifier.W = CheckWritable(SymbolKind(node->UnmappedIdentifier.Sym));
        break;

    case kElementAccess:
        node->ElementAccess.Next->Element.VIn = node->ElementAccess.VIn;
        node->ElementAccess.Next->Element.U = node->ElementAccess.U;
        node->ElementAccess.Next->Element.InhType = node->ElementAccess.InhType;
        CheckTypesInOrder(node->ElementAccess.Next);
        node->ElementAccess.VOut = node->ElementAccess.Next->Element.VOut;
        node->ElementAccess.C = false;
        node->ElementAccess.SynType = NoTree;
        node->ElementAccess.CA = NoConstArray;
        node->ElementAccess.CV.Number = 0;
        node->ElementAccess.W = true;
        break;

    case kSubscript:
        node->Subscript.Next->Element.VIn = node->Subscript.VIn;
        node->Subscript.Next->Element.U = node->Subscript.U;
        node->Subscript.Next->Element.InhType = node->Subscript.InhType;
        CheckTypesInOrder(node->Subscript.Next);
        node->Subscript.Expr->Expr.VIn = node->Subscript.Next->Element.VOut;
        node->Subscript.Expr->Expr.InhType = mInt();
        CheckTypesInOrder(node->Subscript.Expr);
        node->Subscript.VOut = node->Subscript.Expr->Expr.VOut;
        node->Subscript.CB =
            initial_type_check ? (!node->Subscript.Expr->Expr.C) : node->Subscript.CB;
        if (!((ExprFieldList(node->Subscript.Expr) != NoTree ||
               Tree_IsType(node->Subscript.Expr->Expr.SynType, kInt)))) {
            Message("Array subscript not of type INT", xxError, node->Subscript.Pos);
        }
        node->Subscript.C = node->Subscript.Next->Element.C && node->Subscript.Expr->Expr.C;

        node->Subscript.SynType =
            TypeSubscript(node->Subscript.Expr, node->Subscript.Next->Element.SynType,
                          ExprFieldList(node->Subscript.Expr), node->Subscript.Pos);
        if (node->Subscript.C && !IsScalarType(node->Subscript.SynType))
            node->Subscript.CA =
                SubscriptConstArray(node->Subscript.SynType, node->Subscript.Next->Element.CA,
                                    node->Subscript.Expr, node->Subscript.Next->Element.SynType);
        else
            node->Subscript.CA = NoConstArray;
        if (node->Subscript.C && !IsArrayType(node->Subscript.SynType))
            node->Subscript.CV =
                EvalConstSubscript(node->Subscript.SynType, ValConstInt(node->Subscript.Expr),
                                   node->Subscript.Next->Element.CA);
        node->Subscript.W = node->Subscript.Next->Element.W;
        break;

    case kRange:
        node->Range.Next->Element.VIn = node->Range.VIn;
        node->Range.Next->Element.U = node->Range.U;
        node->Range.Next->Element.InhType = node->Range.InhType;
        CheckTypesInOrder(node->Range.Next);
        node->Range.From->Expr.VIn = node->Range.Next->Element.VOut;
        node->Range.From->Expr.InhType = mInt();
        CheckTypesInOrder(node->Range.From);
        node->Range.For->Expr.VIn = node->Range.From->Expr.VOut;
        node->Range.For->Expr.InhType = mInt();
        CheckTypesInOrder(node->Range.For);
        node->Range.VOut = node->Range.For->Expr.VOut;
        node->Range.CUB = initial_type_check
                              ? (!(node->Range.From->Expr.C && node->Range.For->Expr.C))
                              : node->Range.CUB;
        node->Range.CLB = initial_type_check ? (!node->Range.From->Expr.C) : node->Range.CLB;
        if (!(Tree_IsType(node->Range.From->Expr.SynType, kInt))) {
            Message("Range FROM expression not of type INT", xxError, node->Range.Pos);
        }
        if (!(Tree_IsType(node->Range.For->Expr.SynType, kInt))) {
            Message("Range FOR expression not of type INT", xxError, node->Range.Pos);
        }
        node->Range.C =
            node->Range.Next->Element.C && node->Range.From->Expr.C && node->Range.For->Expr.C;

        node->Range.SynType = TypeRange(node->Range.From, node->Range.For,
                                        node->Range.Next->Element.SynType, node->Range.Pos);
        if (node->Range.C)
            node->Range.CA = RangeConstArray(node->Range.SynType, node->Range.Next->Element.CA,
                                             ValConstInt(node->Range.From));
        else
            node->Range.CA = NoConstArray;
        node->Range.CV.Number = 0;
        node->Range.W = node->Range.Next->Element.W;
        break;

    case kExprList:
        node->ExprList.VOut = node->ExprList.VIn;
        node->ExprList.TR = false;
        node->ExprList.C = true;
        node->ExprList.SynType = NoTree;
        break;

    case kNoExpr:
        node->NoExpr.VOut = node->NoExpr.VIn;
        node->NoExpr.TR = false;
        node->NoExpr.C = true;
        node->NoExpr.SynType = NoTree;
        break;

    case kAnExpr:
        node->AnExpr.Next->ExprList.InhType = node->AnExpr.InhType;
        node->AnExpr.Next->ExprList.VIn = node->AnExpr.VIn;
        CheckTypesInOrder(node->AnExpr.Next);
        node->AnExpr.Expr->Expr.VIn = node->AnExpr.Next->ExprList.VOut;

        CheckTypesInOrder(node->AnExpr.Expr);
        node->AnExpr.VOut = node->AnExpr.Expr->Expr.VOut;
        node->AnExpr.TR = initial_type_check ? !(Tree_IsType(node->AnExpr.Next, kNoExpr) ||
                                                      node->AnExpr.Expr->Expr.C)
                                                  : node->AnExpr.TR;
        node->AnExpr.C = node->AnExpr.Next->ExprList.C && node->AnExpr.Expr->Expr.C;
        node->AnExpr.SynType = node->AnExpr.Expr->Expr.SynType;
        break;

    case kProcess:
        node->Process.SpecList->SpecList.VS = node->Process.VS;
        node->Process.SpecList->SpecList.VIn = node->Process.VIn;
        CheckTypesInOrder(node->Process.SpecList);
        node->Process.VOut = node->Process.SpecList->SpecList.VOut;
        node->Process.ATOMIC = false;
        break;

    case kAssign:
        node->Assign.SpecList->SpecList.VS = node->Assign.VS;
        InheritFromType(NoTree, node->Assign.Lval);
        node->Assign.SpecList->SpecList.VIn = node->Assign.VIn;
        CheckTypesInOrder(node->Assign.SpecList);
        node->Assign.Lval->ExprList.VIn = node->Assign.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->Assign.Lval);
        InheritFromType(TypeExprList(node->Assign.Lval), node->Assign.Rval);
        node->Assign.Rval->ExprList.VIn = node->Assign.Lval->ExprList.VOut;
        CheckTypesInOrder(node->Assign.Rval);
        node->Assign.VOut = node->Assign.Rval->ExprList.VOut;
        if (!(CheckValofScope(node->Assign.Lval, node->Assign.VS))) {
            Message("Free variable modified within VALOF", xxError, node->Assign.Pos);
        }
        TypeCheckAssign(node->Assign.Lval, node->Assign.Rval, node->Assign.Pos);
        node->Assign.ATOMIC = true;
        break;

    case kAltType:
        node->AltType.SpecList->SpecList.VS = node->AltType.VS;
        node->AltType.SpecList->SpecList.VIn = node->AltType.VIn;
        CheckTypesInOrder(node->AltType.SpecList);
        node->AltType.VOut = node->AltType.SpecList->SpecList.VOut;
        node->AltType.ATOMIC = false;
        break;

    case kAlt:
        node->Alt.SpecList->SpecList.VS = node->Alt.VS;
        node->Alt.AltList->AltList.VS = node->Alt.VS;
        node->Alt.SpecList->SpecList.VIn = node->Alt.VIn;
        CheckTypesInOrder(node->Alt.SpecList);
        node->Alt.AltList->AltList.VIn = node->Alt.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->Alt.AltList);
        node->Alt.VOut = node->Alt.AltList->AltList.VOut;
        node->Alt.ATOMIC = false;
        break;

    case kAltRep:
        node->AltRep.SpecList->SpecList.VS = node->AltRep.VS;
        node->AltRep.AltList->AltList.VS = node->AltRep.VS;
        node->AltRep.SpecList->SpecList.VIn = node->AltRep.VIn;
        CheckTypesInOrder(node->AltRep.SpecList);
        node->AltRep.Replicator->Replicator.VIn = node->AltRep.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->AltRep.Replicator);
        node->AltRep.AltList->AltList.VIn = node->AltRep.Replicator->Replicator.VOut;
        CheckTypesInOrder(node->AltRep.AltList);
        node->AltRep.VOut = node->AltRep.AltList->AltList.VOut;
        node->AltRep.ATOMIC = false;
        break;

    case kParType:
        node->ParType.SpecList->SpecList.VS = node->ParType.VS;
        node->ParType.SpecList->SpecList.VIn = node->ParType.VIn;
        CheckTypesInOrder(node->ParType.SpecList);
        node->ParType.VOut = node->ParType.SpecList->SpecList.VOut;
        if (!(((node->ParType.PType != xxPlacedPar) || IS_Mode(xxSupportPlaced)))) {
            Message("PLACED PAR not allowed", xxError, node->ParType.Pos);
        }
        node->ParType.ATOMIC = false;
        break;

    case kPar:
        node->Par.SpecList->SpecList.VS = node->Par.VS;
        node->Par.ProcList->ProcList.VS = node->Par.VS;
        node->Par.SpecList->SpecList.VIn = node->Par.VIn;
        CheckTypesInOrder(node->Par.SpecList);
        node->Par.ProcList->ProcList.VIn = node->Par.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->Par.ProcList);
        node->Par.VOut = node->Par.ProcList->ProcList.VOut;
        if (!(((node->Par.PType != xxPlacedPar) || IS_Mode(xxSupportPlaced)))) {
            Message("PLACED PAR not allowed", xxError, node->Par.Pos);
        }
        node->Par.ATOMIC = false;
        break;

    case kParRep:
        node->ParRep.SpecList->SpecList.VS = node->ParRep.VS;
        node->ParRep.SpecList->SpecList.VIn = node->ParRep.VIn;
        CheckTypesInOrder(node->ParRep.SpecList);
        node->ParRep.Replicator->Replicator.VIn = node->ParRep.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->ParRep.Replicator);
        node->ParRep.Process->Process.VIn = node->ParRep.Replicator->Replicator.VOut;
        node->ParRep.Process->Process.VS = node->ParRep.VS;
        CheckTypesInOrder(node->ParRep.Process);
        node->ParRep.VOut = node->ParRep.Process->Process.VOut;
        if (!(((node->ParRep.PType != xxPlacedPar) || IS_Mode(xxSupportPlaced)))) {
            Message("PLACED PAR not allowed", xxError, node->ParRep.Pos);
        }
        node->ParRep.ATOMIC = false;
        break;

    case kProcessor:
        node->Processor.SpecList->SpecList.VS = node->Processor.VS;
        node->Processor.SpecList->SpecList.VIn = node->Processor.VIn;
        CheckTypesInOrder(node->Processor.SpecList);
        node->Processor.Expr->Expr.VIn = node->Processor.SpecList->SpecList.VOut;
        node->Processor.Expr->Expr.InhType = mInt();
        CheckTypesInOrder(node->Processor.Expr);
        node->Processor.Process->Process.VIn = node->Processor.Expr->Expr.VOut;
        node->Processor.Process->Process.VS = node->Processor.VS;
        CheckTypesInOrder(node->Processor.Process);
        node->Processor.VOut = node->Processor.Process->Process.VOut;
        node->Processor.ATOMIC = false;
        break;

    case kIfType:
        node->IfType.SpecList->SpecList.VS = node->IfType.VS;
        node->IfType.SpecList->SpecList.VIn = node->IfType.VIn;
        CheckTypesInOrder(node->IfType.SpecList);
        node->IfType.VOut = node->IfType.SpecList->SpecList.VOut;
        node->IfType.ATOMIC = false;
        break;

    case kIf:
        node->If.SpecList->SpecList.VS = node->If.VS;
        node->If.ChoiceList->ChoiceList.VS = node->If.VS;
        node->If.SpecList->SpecList.VIn = node->If.VIn;
        CheckTypesInOrder(node->If.SpecList);
        node->If.ChoiceList->ChoiceList.VIn = node->If.SpecList->SpecList.VOut;
        node->If.ChoiceList->ChoiceList.InhType = NoTree;
        CheckTypesInOrder(node->If.ChoiceList);
        node->If.VOut = node->If.ChoiceList->ChoiceList.VOut;
        TypeCheckIfList(node->If.ChoiceList);
        node->If.ATOMIC = node->If.ChoiceList->ChoiceList.ATOMIC;
        if (!((node->If.ATOMIC))) {
            MarkNonAtomicIf(node);
        }
        break;

    case kIfRep:
        node->IfRep.SpecList->SpecList.VS = node->IfRep.VS;
        node->IfRep.ChoiceList->ChoiceList.VS = node->IfRep.VS;
        node->IfRep.SpecList->SpecList.VIn = node->IfRep.VIn;
        CheckTypesInOrder(node->IfRep.SpecList);
        node->IfRep.Replicator->Replicator.VIn = node->IfRep.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->IfRep.Replicator);
        node->IfRep.ChoiceList->ChoiceList.VIn = node->IfRep.Replicator->Replicator.VOut;
        node->IfRep.ChoiceList->ChoiceList.InhType = NoTree;
        CheckTypesInOrder(node->IfRep.ChoiceList);
        node->IfRep.VOut = node->IfRep.ChoiceList->ChoiceList.VOut;
        TypeCheckIfList(node->IfRep.ChoiceList);
        node->IfRep.ATOMIC = node->IfRep.ChoiceList->ChoiceList.ATOMIC;
        if (!((node->IfRep.ATOMIC))) {
            MarkNonAtomicIf(node);
        }
        break;

    case kInput:
        node->Input.SpecList->SpecList.VS = node->Input.VS;
        node->Input.SpecList->SpecList.VIn = node->Input.VIn;
        CheckTypesInOrder(node->Input.SpecList);
        node->Input.Element->Element.VIn = node->Input.SpecList->SpecList.VOut;
        node->Input.Element->Element.U = xxInput;
        node->Input.Element->Element.InhType = NoTree;
        CheckTypesInOrder(node->Input.Element);
        InheritFromProtocol(node->Input.Element->Element.SynType, node->Input.ExprList);
        node->Input.ExprList->ExprList.VIn = node->Input.Element->Element.VOut;
        CheckTypesInOrder(node->Input.ExprList);
        node->Input.VOut = node->Input.ExprList->ExprList.VOut;
        if (!(CheckValofScope(node->Input.ExprList, node->Input.VS))) {
            Message("Free variable modified within VALOF", xxError, node->Input.Pos);
        }
        if (!((!Tree_IsType(node->Input.Element->Element.SynType, kTimer)))) {
            TypeCheckTimerInput(node->Input.ExprList, node->Input.Pos);
        } else if (!(Tree_IsType(node->Input.Element->Element.SynType, kChan))) {
            Message("Attempted input on non-channel", xxError, node->Input.Pos);
        } else
            TypeCheckInputProtocol(node->Input.Element->Element.SynType->Chan.Protocol,
                                   node->Input.ExprList, node->Input.Pos);
        node->Input.Element = ReduceElement(node->Input.Element, NoTree);
        ;
        node->Input.ATOMIC = !IsChanType(node->Input.Element->Element.SynType);
        break;

    case kOutput:
        node->Output.SpecList->SpecList.VS = node->Output.VS;
        node->Output.SpecList->SpecList.VIn = node->Output.VIn;
        CheckTypesInOrder(node->Output.SpecList);
        node->Output.Element->Element.VIn = node->Output.SpecList->SpecList.VOut;
        node->Output.Element->Element.U = xxOutput;
        node->Output.Element->Element.InhType = NoTree;
        CheckTypesInOrder(node->Output.Element);
        InheritFromProtocol(node->Output.Element->Element.SynType, node->Output.ExprList);
        node->Output.ExprList->ExprList.VIn = node->Output.Element->Element.VOut;
        CheckTypesInOrder(node->Output.ExprList);
        node->Output.VOut = node->Output.ExprList->ExprList.VOut;
        if (!(Tree_IsType(node->Output.Element->Element.SynType, kChan))) {
            Message("Attempted output on non-channel", xxError, node->Output.Pos);
        } else
            TypeCheckOutputProtocol(node->Output.Element->Element.SynType->Chan.Protocol,
                                    node->Output.ExprList, node->Output.Pos);
        node->Output.Element = ReduceElement(node->Output.Element, NoTree);
        ;
        node->Output.ATOMIC = false;
        break;

    case kCaseIn:
        node->CaseIn.SpecList->SpecList.VS = node->CaseIn.VS;
        node->CaseIn.SpecList->SpecList.VIn = node->CaseIn.VIn;
        CheckTypesInOrder(node->CaseIn.SpecList);
        node->CaseIn.Element->Element.VIn = node->CaseIn.SpecList->SpecList.VOut;
        node->CaseIn.CaseList->CaseList.VS = node->CaseIn.VS;
        node->CaseIn.Element->Element.U = xxInput;
        node->CaseIn.Element->Element.InhType = NoTree;
        CheckTypesInOrder(node->CaseIn.Element);
        node->CaseIn.CaseList->CaseList.VIn = node->CaseIn.Element->Element.VOut;
        node->CaseIn.CaseList->CaseList.InhType = node->CaseIn.Element->Element.SynType;
        CheckTypesInOrder(node->CaseIn.CaseList);
        node->CaseIn.VOut = node->CaseIn.CaseList->CaseList.VOut;
        if (!(Tree_IsType(T = node->CaseIn.Element->Element.SynType, kChan))) {
            Message("Attempted input on non-channel", xxError, node->CaseIn.Pos);
        } else if (!(Tree_IsType(T = T->Chan.Protocol, kNamed))) {
            Message("Attempted CASE input on non-named protocol channel", xxError,
                    node->CaseIn.Pos);
        } else if (!(Tree_IsType(T = SymbolKind(T->Named.Sym), kDefTagPro))) {
            Message("Attempted CASE input on a channel which does not support a tagged protocol",
                    xxError, node->CaseIn.Pos);
        } else
            TypeCheckCaseInputs(T->DefTagPro.TagProList, node->CaseIn.CaseList, node->CaseIn.Pos);
        node->CaseIn.Element = ReduceElement(node->CaseIn.Element, NoTree);
        ;
        node->CaseIn.ATOMIC = false;
        break;

    case kAfter:
        node->After.SpecList->SpecList.VS = node->After.VS;
        node->After.SpecList->SpecList.VIn = node->After.VIn;
        CheckTypesInOrder(node->After.SpecList);
        node->After.Element->Element.VIn = node->After.SpecList->SpecList.VOut;
        node->After.Element->Element.U = xxInput;
        node->After.Element->Element.InhType = NoTree;
        CheckTypesInOrder(node->After.Element);
        node->After.Expr->Expr.VIn = node->After.Element->Element.VOut;
        node->After.Expr->Expr.InhType = mInt();
        CheckTypesInOrder(node->After.Expr);
        node->After.VOut = node->After.Expr->Expr.VOut;
        if (!(Tree_IsType(node->After.Element->Element.SynType, kTimer))) {
            Message("Attempted delayed input on an identifier which is not a timer", xxError,
                    node->After.Pos);
        } else if (!(Tree_IsType(node->After.Expr->Expr.SynType, kInt))) {
            Message("Delayed input expression is not of type INT", xxError, node->After.Pos);
        }
        node->After.Element = ReduceElement(node->After.Element, NoTree);
        ;
        node->After.ATOMIC = false;
        break;

    case kSeqRep:
        node->SeqRep.SpecList->SpecList.VS = node->SeqRep.VS;
        node->SeqRep.SpecList->SpecList.VIn = node->SeqRep.VIn;
        CheckTypesInOrder(node->SeqRep.SpecList);
        node->SeqRep.Replicator->Replicator.VIn = node->SeqRep.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->SeqRep.Replicator);
        node->SeqRep.Process->Process.VIn = node->SeqRep.Replicator->Replicator.VOut;
        node->SeqRep.Process->Process.VS = node->SeqRep.VS;
        CheckTypesInOrder(node->SeqRep.Process);
        node->SeqRep.VOut = node->SeqRep.Process->Process.VOut;
        node->SeqRep.ATOMIC = node->SeqRep.Process->Process.ATOMIC;
        break;

    case kSeq:
        node->Seq.SpecList->SpecList.VS = node->Seq.VS;
        node->Seq.ProcList->ProcList.VS = node->Seq.VS;
        node->Seq.SpecList->SpecList.VIn = node->Seq.VIn;
        CheckTypesInOrder(node->Seq.SpecList);
        node->Seq.ProcList->ProcList.VIn = node->Seq.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->Seq.ProcList);
        node->Seq.VOut = node->Seq.ProcList->ProcList.VOut;
        node->Seq.ATOMIC = node->Seq.ProcList->ProcList.ATOMIC;
        break;

    case kCase:
        node->Case.SpecList->SpecList.VS = node->Case.VS;
        node->Case.SpecList->SpecList.VIn = node->Case.VIn;
        CheckTypesInOrder(node->Case.SpecList);
        node->Case.Selector->Expr.VIn = node->Case.SpecList->SpecList.VOut;
        node->Case.ChoiceList->ChoiceList.VS = node->Case.VS;
        node->Case.Selector->Expr.InhType = DefaultType(node->Case.Selector);
        CheckTypesInOrder(node->Case.Selector);
        node->Case.ChoiceList->ChoiceList.VIn = node->Case.Selector->Expr.VOut;
        node->Case.ChoiceList->ChoiceList.InhType = node->Case.Selector->Expr.SynType;
        CheckTypesInOrder(node->Case.ChoiceList);
        node->Case.VOut = node->Case.ChoiceList->ChoiceList.VOut;
        if (!((Tree_IsType(node->Case.Selector->Expr.SynType, kInteger) ||
               Tree_IsType(node->Case.Selector->Expr.SynType, kByte) ||
               Tree_IsType(node->Case.Selector->Expr.SynType, kBool)))) {
            Message("CASE selector must be of integer or BYTE (or BOOL) type", xxError,
                    node->Case.Pos);
        } else
            TypeCheckCaseList(node->Case.Selector->Expr.SynType, node->Case.ChoiceList, false);
        node->Case.ATOMIC = node->Case.ChoiceList->ChoiceList.ATOMIC;
        break;

    case kWhile:
        node->While.SpecList->SpecList.VS = node->While.VS;
        node->While.SpecList->SpecList.VIn = node->While.VIn;
        CheckTypesInOrder(node->While.SpecList);
        node->While.Expr->Expr.VIn = node->While.SpecList->SpecList.VOut;
        node->While.Expr->Expr.InhType = mBool();
        CheckTypesInOrder(node->While.Expr);
        node->While.Process->Process.VIn = node->While.Expr->Expr.VOut;
        node->While.Process->Process.VS = node->While.VS;
        CheckTypesInOrder(node->While.Process);
        node->While.VOut = node->While.Process->Process.VOut;
        if (!(Tree_IsType(node->While.Expr->Expr.SynType, kBool))) {
            Message("Conditional not of type BOOL", xxError, node->While.Pos);
        }
        node->While.ATOMIC = node->While.Process->Process.ATOMIC;
        break;

    case kSkip:
        node->Skip.SpecList->SpecList.VS = node->Skip.VS;
        node->Skip.SpecList->SpecList.VIn = node->Skip.VIn;
        CheckTypesInOrder(node->Skip.SpecList);
        node->Skip.VOut = node->Skip.SpecList->SpecList.VOut;
        node->Skip.ATOMIC = true;
        break;

    case kStop:
        node->Stop.SpecList->SpecList.VS = node->Stop.VS;
        node->Stop.SpecList->SpecList.VIn = node->Stop.VIn;
        CheckTypesInOrder(node->Stop.SpecList);
        node->Stop.VOut = node->Stop.SpecList->SpecList.VOut;
        node->Stop.ATOMIC = true;
        break;

    case kInstance:
        node->Instance.SpecList->SpecList.VS = node->Instance.VS;
        InheritFromFormals(SymbolKind(node->Instance.Sym), node->Instance.ExprList);
        node->Instance.SpecList->SpecList.VIn = node->Instance.VIn;
        CheckTypesInOrder(node->Instance.SpecList);
        node->Instance.ExprList->ExprList.VIn = node->Instance.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->Instance.ExprList);
        node->Instance.VOut = node->Instance.ExprList->ExprList.VOut;
        if (!(Tree_IsType(SymbolKind(node->Instance.Sym), kDefAProc))) {
            Message("Identifier not declared as a procedure", xxError, node->Instance.Pos);
        } else
            TypeCheckParameters(SymbolKind(node->Instance.Sym)->DefAProc.Formals,
                                node->Instance.ExprList, node->Instance.Pos, node->Instance.VS);
        SymbolKind(node->Instance.Sym)->DefAProc.U = xxUsed;
        ;
        node->Instance.ATOMIC = IsAtomicProc(Symbol(node->Instance.Sym).Kind);
        break;

    case kCCode:
        node->CCode.SpecList->SpecList.VS = node->CCode.VS;
        node->CCode.SpecList->SpecList.VIn = node->CCode.VIn;
        CheckTypesInOrder(node->CCode.SpecList);
        node->CCode.VOut = node->CCode.SpecList->SpecList.VOut;
        node->CCode.ATOMIC = true;
        break;

    case kNullProcess:
        node->NullProcess.SpecList->SpecList.VS = node->NullProcess.VS;
        node->NullProcess.SpecList->SpecList.VIn = node->NullProcess.VIn;
        CheckTypesInOrder(node->NullProcess.SpecList);
        node->NullProcess.VOut = node->NullProcess.SpecList->SpecList.VOut;
        node->NullProcess.ATOMIC = false;
        break;

    case kAltList:
        node->AltList.VOut = node->AltList.VIn;
        break;

    case kNoAlt:
        node->NoAlt.VOut = node->NoAlt.VIn;
        break;

    case kAnAlts:
        node->AnAlts.SpecList->SpecList.VS = node->AnAlts.VS;
        node->AnAlts.Next->AltList.VS = node->AnAlts.VS;
        node->AnAlts.SpecList->SpecList.VIn = node->AnAlts.VIn;
        CheckTypesInOrder(node->AnAlts.SpecList);
        node->AnAlts.Next->AltList.VIn = node->AnAlts.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->AnAlts.Next);
        node->AnAlts.VOut = node->AnAlts.Next->AltList.VOut;
        break;

    case kAnAlt:
        node->AnAlt.SpecList->SpecList.VS = node->AnAlt.VS;
        node->AnAlt.Guard->Guard.VS = node->AnAlt.VS;
        node->AnAlt.Next->AltList.VS = node->AnAlt.VS;
        node->AnAlt.SpecList->SpecList.VIn = node->AnAlt.VIn;
        CheckTypesInOrder(node->AnAlt.SpecList);
        node->AnAlt.Next->AltList.VIn = node->AnAlt.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->AnAlt.Next);
        node->AnAlt.Guard->Guard.VIn = node->AnAlt.Next->AltList.VOut;
        CheckTypesInOrder(node->AnAlt.Guard);
        node->AnAlt.VOut = node->AnAlt.Guard->Guard.VOut;
        break;

    case kANewAlt:
        node->ANewAlt.SpecList->SpecList.VS = node->ANewAlt.VS;
        node->ANewAlt.Next->AltList.VS = node->ANewAlt.VS;
        node->ANewAlt.SpecList->SpecList.VIn = node->ANewAlt.VIn;
        CheckTypesInOrder(node->ANewAlt.SpecList);
        node->ANewAlt.Next->AltList.VIn = node->ANewAlt.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->ANewAlt.Next);
        node->ANewAlt.AltType->AltType.VIn = node->ANewAlt.Next->AltList.VOut;
        node->ANewAlt.AltType->AltType.VS = node->ANewAlt.VS;
        CheckTypesInOrder(node->ANewAlt.AltType);
        node->ANewAlt.VOut = node->ANewAlt.AltType->AltType.VOut;
        break;

    case kGuard:
        node->Guard.Expr->Expr.VIn = node->Guard.VIn;
        node->Guard.Expr->Expr.InhType = mBool();
        CheckTypesInOrder(node->Guard.Expr);
        if (!(Tree_IsType(node->Guard.Expr->Expr.SynType, kBool))) {
            Message("Alternation guard is not of type boolean", xxError, node->Guard.Pos);
        }
        node->Guard.VOut = node->Guard.Expr->Expr.VOut;
        break;

    case kAltInput:
        node->AltInput.Expr->Expr.VIn = node->AltInput.VIn;
        node->AltInput.Expr->Expr.InhType = mBool();
        CheckTypesInOrder(node->AltInput.Expr);
        if (!(Tree_IsType(node->AltInput.Expr->Expr.SynType, kBool))) {
            Message("Alternation guard is not of type boolean", xxError, node->AltInput.Pos);
        }
        node->AltInput.Input->Input.VIn = node->AltInput.Expr->Expr.VOut;
        node->AltInput.Input->Input.VS = node->AltInput.VS;
        CheckTypesInOrder(node->AltInput.Input);
        node->AltInput.Process->Process.VIn = node->AltInput.Input->Input.VOut;
        node->AltInput.Process->Process.VS = node->AltInput.VS;
        CheckTypesInOrder(node->AltInput.Process);
        node->AltInput.VOut = node->AltInput.Process->Process.VOut;
        break;

    case kAltTimer:
        node->AltTimer.Expr->Expr.VIn = node->AltTimer.VIn;
        node->AltTimer.Expr->Expr.InhType = mBool();
        CheckTypesInOrder(node->AltTimer.Expr);
        if (!(Tree_IsType(node->AltTimer.Expr->Expr.SynType, kBool))) {
            Message("Alternation guard is not of type boolean", xxError, node->AltTimer.Pos);
        }
        node->AltTimer.After->After.VIn = node->AltTimer.Expr->Expr.VOut;
        node->AltTimer.After->After.VS = node->AltTimer.VS;
        CheckTypesInOrder(node->AltTimer.After);
        node->AltTimer.Process->Process.VIn = node->AltTimer.After->After.VOut;
        node->AltTimer.Process->Process.VS = node->AltTimer.VS;
        CheckTypesInOrder(node->AltTimer.Process);
        node->AltTimer.VOut = node->AltTimer.Process->Process.VOut;
        break;

    case kAltCaseIn:
        node->AltCaseIn.Expr->Expr.VIn = node->AltCaseIn.VIn;
        node->AltCaseIn.Expr->Expr.InhType = mBool();
        CheckTypesInOrder(node->AltCaseIn.Expr);
        if (!(Tree_IsType(node->AltCaseIn.Expr->Expr.SynType, kBool))) {
            Message("Alternation guard is not of type boolean", xxError, node->AltCaseIn.Pos);
        }
        node->AltCaseIn.CaseIn->CaseIn.VIn = node->AltCaseIn.Expr->Expr.VOut;
        node->AltCaseIn.CaseIn->CaseIn.VS = node->AltCaseIn.VS;
        CheckTypesInOrder(node->AltCaseIn.CaseIn);
        node->AltCaseIn.VOut = node->AltCaseIn.CaseIn->CaseIn.VOut;
        break;

    case kNoInput:
        node->NoInput.Expr->Expr.VIn = node->NoInput.VIn;
        node->NoInput.Expr->Expr.InhType = mBool();
        CheckTypesInOrder(node->NoInput.Expr);
        if (!(Tree_IsType(node->NoInput.Expr->Expr.SynType, kBool))) {
            Message("Alternation guard is not of type boolean", xxError, node->NoInput.Pos);
        }
        node->NoInput.Process->Process.VIn = node->NoInput.Expr->Expr.VOut;
        node->NoInput.Process->Process.VS = node->NoInput.VS;
        CheckTypesInOrder(node->NoInput.Process);
        node->NoInput.VOut = node->NoInput.Process->Process.VOut;
        break;

    case kChoiceList:
        node->ChoiceList.VOut = node->ChoiceList.VIn;
        node->ChoiceList.ATOMIC = false;
        node->ChoiceList.SynType = NoTree;
        break;

    case kNoChoice:
        node->NoChoice.VOut = node->NoChoice.VIn;
        node->NoChoice.ATOMIC = true;
        node->NoChoice.SynType = NoTree;
        break;

    case kAChoices:
        node->AChoices.SpecList->SpecList.VS = node->AChoices.VS;
        node->AChoices.Next->ChoiceList.VS = node->AChoices.VS;
        node->AChoices.SpecList->SpecList.VIn = node->AChoices.VIn;
        CheckTypesInOrder(node->AChoices.SpecList);
        node->AChoices.Next->ChoiceList.VIn = node->AChoices.SpecList->SpecList.VOut;
        node->AChoices.Next->ChoiceList.InhType = node->AChoices.InhType;
        CheckTypesInOrder(node->AChoices.Next);
        node->AChoices.VOut = node->AChoices.Next->ChoiceList.VOut;
        node->AChoices.ATOMIC = false;
        node->AChoices.SynType = NoTree;
        break;

    case kAChoice:
        node->AChoice.SpecList->SpecList.VS = node->AChoice.VS;
        InheritFromType(
            InheritLhsType(node->AChoice.InhType, node->AChoice.ExprList->ExprList.DefType),
            node->AChoice.ExprList);
        node->AChoice.Next->ChoiceList.VS = node->AChoice.VS;
        node->AChoice.SpecList->SpecList.VIn = node->AChoice.VIn;
        CheckTypesInOrder(node->AChoice.SpecList);
        node->AChoice.Next->ChoiceList.VIn = node->AChoice.SpecList->SpecList.VOut;
        node->AChoice.Next->ChoiceList.InhType = node->AChoice.InhType;
        CheckTypesInOrder(node->AChoice.Next);
        node->AChoice.ExprList->ExprList.VIn = node->AChoice.Next->ChoiceList.VOut;
        CheckTypesInOrder(node->AChoice.ExprList);
        node->AChoice.Process->Process.VIn = node->AChoice.ExprList->ExprList.VOut;
        node->AChoice.Process->Process.VS = node->AChoice.VS;
        CheckTypesInOrder(node->AChoice.Process);
        node->AChoice.VOut = node->AChoice.Process->Process.VOut;
        node->AChoice.ATOMIC =
            (node->AChoice.Next->ChoiceList.ATOMIC && node->AChoice.Process->Process.ATOMIC);
        node->AChoice.SynType = NoTree;
        break;

    case kANewIf:
        node->ANewIf.SpecList->SpecList.VS = node->ANewIf.VS;
        node->ANewIf.Next->ChoiceList.VS = node->ANewIf.VS;
        node->ANewIf.SpecList->SpecList.VIn = node->ANewIf.VIn;
        CheckTypesInOrder(node->ANewIf.SpecList);
        node->ANewIf.Next->ChoiceList.VIn = node->ANewIf.SpecList->SpecList.VOut;
        node->ANewIf.Next->ChoiceList.InhType = node->ANewIf.InhType;
        CheckTypesInOrder(node->ANewIf.Next);
        node->ANewIf.IfType->IfType.VIn = node->ANewIf.Next->ChoiceList.VOut;
        node->ANewIf.IfType->IfType.VS = node->ANewIf.VS;
        CheckTypesInOrder(node->ANewIf.IfType);
        node->ANewIf.VOut = node->ANewIf.IfType->IfType.VOut;
        node->ANewIf.ATOMIC =
            (node->ANewIf.Next->ChoiceList.ATOMIC && node->ANewIf.IfType->IfType.ATOMIC);
        node->ANewIf.SynType = NoTree;
        break;

    case kProcList:
        node->ProcList.VOut = node->ProcList.VIn;
        node->ProcList.ATOMIC = false;
        break;

    case kNoProcess:
        node->NoProcess.VOut = node->NoProcess.VIn;
        node->NoProcess.ATOMIC = true;
        break;

    case kAProcess:
        node->AProcess.Next->ProcList.VS = node->AProcess.VS;
        node->AProcess.Next->ProcList.VIn = node->AProcess.VIn;
        CheckTypesInOrder(node->AProcess.Next);
        node->AProcess.Process->Process.VIn = node->AProcess.Next->ProcList.VOut;
        node->AProcess.Process->Process.VS = node->AProcess.VS;
        CheckTypesInOrder(node->AProcess.Process);
        node->AProcess.VOut = node->AProcess.Process->Process.VOut;
        node->AProcess.ATOMIC =
            (node->AProcess.Next->ProcList.ATOMIC && node->AProcess.Process->Process.ATOMIC);
        break;

    case kCaseList:
        node->CaseList.VOut = node->CaseList.VIn;
        break;

    case kNoCase:
        node->NoCase.VOut = node->NoCase.VIn;
        break;

    case kACase:
        node->ACase.Next->CaseList.VS = node->ACase.VS;
        InheritFromProtocol(node->ACase.InhType, node->ACase.ExprList);
        node->ACase.SpecList->SpecList.VS = node->ACase.VS;
        node->ACase.Next->CaseList.VIn = node->ACase.VIn;
        node->ACase.Next->CaseList.InhType = node->ACase.InhType;
        CheckTypesInOrder(node->ACase.Next);
        node->ACase.SpecList->SpecList.VIn = node->ACase.Next->CaseList.VOut;
        CheckTypesInOrder(node->ACase.SpecList);
        node->ACase.ExprList->ExprList.VIn = node->ACase.SpecList->SpecList.VOut;
        CheckTypesInOrder(node->ACase.ExprList);
        node->ACase.Process->Process.VIn = node->ACase.ExprList->ExprList.VOut;
        node->ACase.Process->Process.VS = node->ACase.VS;
        CheckTypesInOrder(node->ACase.Process);
        node->ACase.VOut = node->ACase.Process->Process.VOut;
        break;
    default:
        break;
    }
}
