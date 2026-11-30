#ifndef SPOC_TREE_H
#define SPOC_TREE_H

#include <stdint.h>
#include "Scanner.h"
#include "Errors.h"

#define NoTree ((tTree)0)

enum {
#define TREE_NODE(name, id, last, fields, reverse, dump_last, params, init) k##name = id,
#include "TreeNodes.def"
#undef TREE_NODE
    TreeKindCount
};

typedef unsigned char Tree_tKind;
typedef union Tree_Node *tTree;
typedef void (*Tree_tProcTree)(tTree);

  #include "Symbol.h"

  typedef enum { xxPrototype, xxCDirectives, xxLibrary, xxUsageWarnings,		/* Compile time modes */
		 xxCheckConversions, xxCheckInternals, xxCheckArrays, xxCheckRanges,	/* Error checking modes */
		 xxOccamLines, xxOccamDebug, xxLinesAsComments, 			/* Debugging */
		 xxSupportINT64, xxLittleEndian, xx16bitINT, xxEmulate,	 		/* Target Architecture */
		 xxSimulatedServer, xxCallF90,
		 xxInmosExtensions, xxUserDataTypes, xxSupportPlaced, xxNoFreeVars, xxPrettyC,
		 xxNoUsageChecking
	       } eExtnModes;

  extern int ExtnModes;
  #define CHK_Mode(x,p) if (!((1<<x)&ExtnModes)) Message("Grammar not allowed under current mode",xxError,p)
  #define ADD_Mode(x)   (ExtnModes|=(1<<x))
  #define REM_Mode(x)   (ExtnModes&=(~(1<<x)))
  #define TOG_Mode(x)   (ExtnModes^=(1<<x))
  #define IS_Mode(x)    ((1<<x)&ExtnModes)
  #define BIT_Mode(x)   (1<<x)
  #define GET_Mode()    (ExtnModes)

  #define SET_Mode(x,b) ((b) ? (ADD_Mode(x)) : (REM_Mode(x)))

  #define ADD_Flag(x,f)   ((f)|=(1<<x))
  #define REM_Flag(x,f)   ((f)&=(~(1<<x)))
  #define TOG_Flag(x,f)   ((f)^=(1<<x))
  #define IS_Flag(x,f)    ((1<<x)&(f))

  typedef tTree tType;

  typedef unsigned char *tConstArray;
  #define NoConstArray ((tConstArray)NULL)

  #define DoBndChk(S) S->Subscript.CB
  #define DoLwrBndChk(R) R->Range.CLB
  #define DoUprBndChk(R) R->Range.CUB

  #define ConstFlag(E) E.C
  #define IsConstInt(E) (Tree_IsType(ExprType(E),kInteger) && ConstFlag(E->Expr))
  #define ValConstInt(E) E->Expr.CV.Number

  #define ElementalConst(E) E->Elemental.CA
  #define StringConst(S) S->StringElement.CA

  #define IsConstExpr(E) ConstFlag(E->Expr)
  #define ValConstExpr(E) E->Expr.CV

  #define IsConstIntElement(E) (Tree_IsType(ElementType(E),kInteger) && ConstFlag(E->Element))
  #define ValConstIntElement(E) E->Element.CV.Number

  #define IsConstIntExprList(E) (Tree_IsType(ExprListType(E),kInteger) && ConstFlag(E->ExprList))
  #define IsConstExprList(E)    (ConstFlag(E->ExprList))

  #define ParType(P) (P->ParType.PType)
  #define AltIsPri(P) (P->AltType.Pri)
  typedef enum { xxPar, xxPriPar, xxPlacedPar } tParType;

  #define IsLVIdent(I) I->Identifier.LV
  #define ExprType(E) E->Expr.SynType
  #define ExprListType(E) E->ExprList.SynType
  #define ChoiceListType(E) E->ChoiceList.SynType
  #define ElementType(E) E->Element.SynType
  #define ElementalType(E) E->Elemental.SynType
  #define ExprFieldList(E) E->Expr.FLOut
  
  #define Writable(E) E->Element.W
  #define TempRequired(EL) EL->ExprList.TR

  typedef enum { xxUnused, xxUsed, xxInput, xxOutput, xxInOut } tUsage; 
  extern tUsage UpdateUsage(tUsage old, tUsage new);

  /*{{{  VUsage*/
  enum { xxxAccess,xxxLRead,xxxLWrite,xxxNLRead,xxxNLWrite,xxxAtomic };
  #define xxLRead   (1<<xxxLRead)
  #define xxLWrite  (1<<xxxLWrite)
  #define xxNLRead  (1<<xxxNLRead)
  #define xxNLWrite (1<<xxxNLWrite)
  #define xxAtomic  (1<<xxxAtomic)
  #define xxAccess  (1<<xxxAccess)
  
  #define AddVUsage(S,U)  { SymbolUsage(S) |= (U); }
  
  #define AddRVUsage(S,P) { tVUsage u = (SymbolDepth(S)<=SymbolDepth(P)) ?  xxNLRead :  xxLRead; AddVUsage(S,xxAccess | u); MarkRefParent(S,SymbolKind(P),xxNLRead); }
  #define AddWVUsage(S,P) { tVUsage u = (SymbolDepth(S)<=SymbolDepth(P)) ? xxNLWrite : xxLWrite; AddVUsage(S,xxAccess | u); MarkRefParent(S,SymbolKind(P),xxNLWrite);}
  /*}}}*/

  typedef enum { xxOccam, xxAtomicOccam, xxF90, xxF77, xxC } tLang;

  typedef tTree tChain;
  typedef tTree tFrame;
  typedef tTree tChoiceList;
  typedef tTree tIfType;

  extern FILE *yyf;

  typedef struct tParUsageStruct tParUsageStruct;
  typedef tParUsageStruct* tParUsage;

  typedef struct tLinExpr tLinExpr;
  typedef tLinExpr* pLinExpr;
  #include "Omega.h"
  #include "ParUsage.h"



/* Alternate views of a node retain common field offsets for existing passes. */
typedef struct {
    Tree_tKind kind;
    unsigned short references;
} TreeNodeHeader;

#define TREE_FIELD(type, field, child, node) type field;
#define TREE_NODE(name, id, last, fields, reverse, dump_last, params, init) \
    typedef struct { TreeNodeHeader header; fields(TREE_FIELD, name) } y##name;
#include "TreeNodes.def"
#undef TREE_NODE
#undef TREE_FIELD

union Tree_Node {
    Tree_tKind Kind;
    TreeNodeHeader header;
#define TREE_NODE(name, id, last, fields, reverse, dump_last, params, init) y##name name;
#include "TreeNodes.def"
#undef TREE_NODE
};

extern tTree TreeRoot;
extern char *const Tree_NodeName[TreeKindCount];
extern const unsigned short Tree_NodeSize[TreeKindCount];

tTree MakeTree(Tree_tKind kind);
bool Tree_IsType(tTree tree, Tree_tKind kind);

#define TREE_NODE(name, id, last, fields, reverse, dump_last, params, init) tTree m##name params;
#include "TreeNodes.def"
#undef TREE_NODE

void WriteTreeNode(FILE *file, tTree tree);
void WriteTree(FILE *file, tTree tree);
void TraverseTreeTD(tTree tree, Tree_tProcTree visit);
void TraverseTreeBU(tTree tree, Tree_tProcTree visit);
tTree ReverseTree(tTree tree);
tTree CopyTree(tTree tree);
bool CheckTree(tTree tree);
void QueryTree(tTree tree);

#endif
