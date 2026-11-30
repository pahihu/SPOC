#ifndef SPOC_TYPECHK_H
#define SPOC_TYPECHK_H

#include "Tree.h"

#define MOSTPOSINT32 ((tInt)((long)0x7FFFFFFFL))
#define MOSTNEGINT32 (~MOSTPOSINT32)
#define INT32MASK ((tInt)((tUInt)0xFFFFFFFFUL))

#define MOSTPOSINT16 ((tInt)((short)0x7FFFUL))
#define MOSTNEGINT16 ((tInt)((short)0x8000UL))
#define INT16MASK ((tInt)((tUInt)0xFFFFUL))

#define MOSTPOSINT (IS_Mode(xx16bitINT) ? MOSTPOSINT16 : MOSTPOSINT32)
#define MOSTNEGINT (IS_Mode(xx16bitINT) ? MOSTNEGINT16 : MOSTNEGINT32)
#define INTMASK (IS_Mode(xx16bitINT) ? INT16MASK : INT32MASK)

#define MOSTPOSBYTE ((tInt)0xff)
#define MOSTNEGBYTE ((tInt)0)
#define BYTEMASK ((tInt)0xff)
#define BOOLMASK ((tInt)0x01)

#ifdef SUPPORT_INT64
#define MOSTPOSINT64 ((tInt)0x7FFFFFFFFFFFFFFFLL)
#define MOSTNEGINT64 (~MOSTPOSINT64)
#define INT64MASK ((tInt)~0LL)
#define RNGCHKINT32(v) (((v) >= MOSTNEGINT) && (v <= MOSTPOSINT))
#else
#define MOSTPOSINT64 MOSTPOSINT32
#define MOSTNEGINT64 MOSTNEGINT32
#define RNGCHKINT32(v) (true)
#endif

#define USER_ALIGNMENT 8

void RetypeConst(int ss, tConstArray src, int ds, tConstArray dest);

extern tTree GetTagProtocol(tTree);
extern void LookupProtocolTag(tIdent, tPosition, tTree, tSymbol *);
extern bool SameBaseType(tTree, tTree);
extern bool SameUnderlyingType(tTree, tTree);
extern int CountExprs(tTree);
extern tTree CreateFuncCall(tPosition, tSymbol, tTree, tInt);
extern tTree CreateProcCall(tPosition, tTree, tSymbol, tTree, tSymbol);
extern tTree DefaultType(tTree);
extern tTree TransformUserLiterals(tTree, tTree);
extern tTree SynthDefType(tTree, tTree, tTree);
extern tTree SynthDefTableType(tTree);
extern tTree SynthDefSubscriptType(tTree, tTree);
extern void InheritFromFormals(tTree, tTree);
extern void InheritFromProtocol(tTree, tTree);
extern void InheritFromTable(tTree, tTree);
extern void InheritFromType(tTree, tTree);
extern tTree InheritLhsType(tTree, tTree);
extern bool CheckValidUserType(tTree);
extern tTree GetFieldList(tTree);
extern tTree LookupField(tIdent, tPosition, tTree, tSymbol *);
extern tTree TypeUserDataType(tTree, tSymbol, tPosition);
extern bool IsUserDataType(tTree);
extern void TypeFormals(tTree);
extern void TypeDecl(tTree, tTree);
extern tTree TypeAbbrev(tTree, tTree, tPosition);
extern tTree TypeSubscript(tTree, tTree, tTree, tPosition);
extern tTree TypeRange(tTree, tTree, tTree, tPosition);
extern tTree TypeBinary(tTree, tTree, tTree, tPosition);
extern tTree TypeUnary(tTree, tTree, tPosition);
extern tTree TypeExprList(tTree);
extern tTree TypeTable(tTree, tTree, tTree);
extern tTree TypeTableExpr(tTree);
extern tTree TypeString(int, tTree, tPosition);
extern tTree StripTypeList(tTree);
extern void TypeCheckAssign(tTree, tTree, tPosition);
extern void TypeCheckResults(tTree, tTree, tPosition);
extern void TypeCheckParameters(tTree, tTree, tPosition, int);
extern void TypeCheckIfList(tTree);
extern void TypeCheckTimerInput(tTree, tPosition);
extern void TypeCheckInputProtocol(tTree, tTree, tPosition);
extern void TypeCheckOutputProtocol(tTree, tTree, tPosition);
extern void TypeCheckCaseInputs(tTree, tTree, tPosition);
extern void TypeCheckCaseList(tTree, tTree, bool);
extern void TypeCheckRetypes(tTree, tTree, tTree, tPosition);
extern bool CheckWritable(tTree);
extern bool CheckWritableExprList(tTree);
extern bool CheckForVals(tTree);
extern bool CheckValofScope(tTree, int);
extern bool IsChanOrTimerType(tTree);
extern bool IsTimerType(tTree);
extern bool IsChanType(tTree);
extern bool IsArrayType(tTree);
extern bool IsScalarType(tTree);
extern bool IsComputableType(tTree);
extern int CalcTypeSize(tTree);
extern int CalcOffset(tTree, tTree);
extern bool CheckEvalBiOp(tTree, tTree);
extern bool CheckEvalUniOp(tTree, tTree, tTree);
extern tValue EvalBiExpr(tPosition, tTree, tValue, tTree, tValue);
extern tValue EvalUniExpr(tTree, tTree, tTree);
extern tTree ReduceElement(tTree, tTree);
extern tTree ReduceElemental(tTree);
extern bool CheckConstConvert(tTree);
extern tValue EvalConstConvert(tPosition, tTree, tTree);
extern tValue CheckConst(tPosition, tTree, tInt, bool);
extern bool CheckConstRoundTrunc(tTree, tTree);
extern tValue EvalConstRound(tPosition, tTree, tTree, tValue);
extern tValue EvalConstTrunc(tPosition, tTree, tTree, tValue);
extern bool CheckConstId(tTree);
extern tValue EvalConstId(tTree);
extern tTree MakeConstInt(int, tPosition);
extern bool CheckValidDeclType(tTree);
extern bool CheckFuncType(tTree);
extern tValue EvalConstSubscript(tTree, int, tConstArray);
extern tInt EvalMostPos(tTree);
extern tInt EvalMostNeg(tTree);
extern tInt TestIntOVF(tPosition, tTree, tInt);
extern tInt SignExtendInt(tTree, tInt);
extern void UpdateElementalUsage(tTree, tUsage);
extern tConstArray ConstArrayFromString(tTree, tStringRef);
extern tConstArray ConstArrayFromExprList(tTree, tTree);
extern tConstArray ConstArrayFromDecl(tTree, tTree);
extern tConstArray SubscriptConstArray(tTree, tConstArray, tTree, tTree);
extern tConstArray RangeConstArray(tTree, tConstArray, int);
extern tValue ReadConstArray(tTree, tConstArray);
extern void WriteConstArray(tTree, tValue, tConstArray);
extern tTree ArrayPrimType(tTree);
extern void MarkNonAtomicIf(tTree IF);

#endif
