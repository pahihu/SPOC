/* Emit Occam source from the syntax tree. */

#include "OccamOut.h"
#include <stdio.h>
#include <string.h>
#include "Tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <TypeChk.h>

/*{{{  statics*/
static int indent = 0;
static int col = 0;
static bool NL = false;
extern FILE *yyf;
static _Noreturn void PassFailed(const char *routine);

/*}}}*/
/*{{{  defines*/

static void Indent()
{
    if (!NL)
        fputc('\n', yyf);
    NL = true;
    indent += 2;
}

static void Outdent()
{
    if (!NL)
        fputc('\n', yyf);
    NL = true;
    indent -= 2;
}

static void NewLine()
{
    if (!NL)
        fputc('\n', yyf);
    NL = true;
}

static void DoNL()
{
    if (NL == true) {
        int i;
        NL = false;
        for (i = 0; i < indent; i++)
            fputc(' ', yyf);
        col = indent;
    }
}

#define WriteInt(a)                                                                                \
    {                                                                                              \
        DoNL();                                                                                    \
        col += fprintf(yyf, "%d", (int)a);                                                         \
    }
#define WriteReal(a)                                                                               \
    {                                                                                              \
        DoNL();                                                                                    \
        col += fprintf(yyf, "%*G", a.RNumber.p, a.RNumber.n);                                      \
    }
#define WriteByte(a)                                                                               \
    {                                                                                              \
        DoNL();                                                                                    \
        col += fprintf(yyf, "\'*#%02X\'", (unsigned)a);                                            \
    }
#define WriteBool(a)                                                                               \
    {                                                                                              \
        DoNL();                                                                                    \
        col += fprintf(yyf, "%s", (a) ? "TRUE" : "FALSE");                                         \
    }
#define WriteStr(a)                                                                                \
    {                                                                                              \
        DoNL();                                                                                    \
        col += fprintf(yyf, "%s", a);                                                              \
    }
#define WriteChar(a)                                                                               \
    {                                                                                              \
        DoNL();                                                                                    \
        col += 1;                                                                                  \
        fputc(a, yyf);                                                                             \
    }
#define WriteId(a)                                                                                 \
    {                                                                                              \
        DoNL();                                                                                    \
        WriteIdent(yyf, a);                                                                        \
    }

#define SetIndent(a) (a = indent, indent = col)
#define ClearIndent(a) (indent = a)
#define COND_Write(b, s)                                                                           \
    {                                                                                              \
        if (b)                                                                                     \
            WriteText(s);                                                                          \
    }

#define SizeInt sizeof(int)

#define WriteText(s)                                                                               \
    {                                                                                              \
        DoNL();                                                                                    \
        col += fprintf(yyf, "%s", s);                                                              \
    }

static void WriteSym(tSymbol s)
{
    DoNL();
    if (Symbol(s).Id == NoIdent)
        col += fprintf(yyf, "tmp.%d", s);
    else {
        tStringRef id;
        id = GetStringRef(Symbol(s).Id);
        col += LengthSt(id);
        WriteIdent(yyf, Symbol(s).Id);
    }
}

#define WarnNotImp(P, S) ErrorMessageI(xxNotImplemented, xxWarning, P, xxString, S)

#define IsPrintable(c) (((c) >= ' ') && ((c) <= '~'))

/*}}}*/
/*{{{  functions*/
/*{{{  static void WriteOccStr(char *str,int len)*/
static void WriteOccStr(char *str, int len)
{
    int i;

    for (i = 0; i < len; i++) {
        char c = str[i];

        if (c == '*' || c == '"' || c == '\'') {
            fprintf(yyf, "*%c", c);
            col += 2;
        } else if (IsPrintable(c)) {
            fputc(c, yyf);
            col++;
        } else if (c == 13) {
            fprintf(yyf, "*c");
            col += 2;
        } else if (c == 10) {
            fprintf(yyf, "*n");
            col += 2;
        } else if (c == '\t') {
            fprintf(yyf, "*t");
            col += 2;
        } else {
            fprintf(yyf, "*#%02x", c);
            col += 4;
        }
    }
}

/*}}}*/
/*{{{  void WriteStrRef(tStringRef r)*/
void WriteStrRef(tStringRef r)
{
    char *temp;
    int len = LengthSt(r);

    DoNL();

    if ((temp = malloc((len == 0) ? 1 : len + 1)) == NULL)
        PassFailed("Out of heap");
    else {
        int i;

        StGetString(r, temp);
        WriteOccStr(temp, len);
        free(temp);
    }
}

/*}}}*/
/*{{{  void WritetInt(tInt val,bool int64)*/
static void WritetInt(tInt val, bool int64)
{
    char str[20];
    int len = 0;
    bool neg = (val < 0);
    tInt value = (neg) ? -val : val;
    bool hex = (val > 1000000) || (val < -1000000);

    DoNL();

    if (hex) {
        int digits = (int64) ? 16 : 8;
        char hexdigits[] = "0123456789ABCDEF";

        while (len < digits) {
            str[len++] = hexdigits[val & 15];
            val = val >> 4;
        }
        while (len > 1 && str[len - 1] == '0')
            --len;

        fprintf(yyf, "#");
    } else {
        while (len == 0 || value > 0) {
            str[len++] = '0' + (value % 10);
            value = value / 10;
        }
        if (neg)
            fputc('-', yyf);
    }

    {
        int i = 0;
        int j = len - 1;
        char c;

        while (i < j) {
            c = str[i];
            str[i++] = str[j];
            str[j--] = c;
        }
    }

    str[len] = 0;
    fprintf(yyf, "%s", str);
}

/*}}}*/
/*{{{  void OutputOccam(char *name, tTree Root)*/
void OutputOccam(char *name, tTree Root)
{
    FILE *savef = yyf;

    yyf = stdout;
    if (strcmp(name, "-") != 0)
        if ((yyf = fopen(name, "w")) == NULL)
            MessageI("Cannot open file ", xxFatal, NoPosition, xxString, name);

    Code(Root);
    if (ferror(yyf))
        Message("Error writing output file", xxFatal, NoPosition);
    if (yyf != stdout)
        if (fclose(yyf))
            Message("Error writing output file", xxFatal, NoPosition);

    yyf = savef;
}

/*}}}*/
/*}}}*/
/*{{{  field support*/
#define MAX_FIELD_DEPTH 100
static tSymbol Fields[MAX_FIELD_DEPTH];
static int Field_Depth = 0;

static void WriteFields()
{
    int i;
    for (i = 0; i < Field_Depth; i++) {
        WriteStr("..");
        WriteSym(Fields[i]);
    }
}

#define PushField(S) Fields[Field_Depth++] = S
#define PopField() Field_Depth--

/*}}}*/

static _Noreturn void PassFailed(const char *routine)
{
    (void)fprintf(stderr, "Error: module OccamOut, routine %s failed\n", routine);
    exit(EXIT_FAILURE);
}

static void CodeDeclList(tTree yyP2);
static void CodeDecl(tTree yyP4, tSymbol yyP3);
static void CodeDeclFields(tSymbol yyP6, tTree yyP5);
static void CodeAbbrev(tTree yyP8, tTree yyP7);
static void CodeAbbrevFields(tTree yyP10, tTree yyP9);
static void CodeFormals(tTree yyP11);
static void CodeFormal(tTree yyP13, tTree yyP12);
static void CodeFormalFields(tTree yyP15, tTree yyP14);
static void CodeComplexExpr(tTree yyP18, tTree yyP17, char yyP16);
static void CodeExprFields(tTree yyP21, tTree yyP20, char yyP19);
static void CodeUserProtocol(tTree yyP23, tTree yyP22);
static void CodeUserProtocolFields(tTree yyP25, tTree yyP24);
static void SemiSep(tTree yyP26);
static void CodeExpr(tTree yyP27);
static void CodeElemental(tTree yyP28);
static void CodeConst(tTree yyP30, tValue yyP29);
static void CodeBy(tTree yyP31);
static void CodeOp(tTree yyP32);
static void CodeUserType(tTree yyP35, char yyP34);
static void CodeTypeFields(tTree yyP37, char yyP36);
static void CodeConstArray(tTree yyP39, tConstArray yyP38);

void Code(tTree yyP1)
{

    switch (yyP1->Kind) {
    case kASpec: {
        Code(yyP1->ASpec.Spec);
        Code(yyP1->ASpec.Next);
    }
        return;

    case kNoSpec:
        return;

    case kIs: {
        CodeAbbrev(yyP1, yyP1->Is.Type);
    }
        return;

    case kVal: {
        CodeAbbrev(yyP1, yyP1->Val.Type);
    }
        return;

    case kRetypes:
    case kReshapes: {
        CodeType(yyP1->Retypes.Type);
        WriteSym(yyP1->Retypes.Sym);
        WriteText(" RETYPES ");
        CodeElemental(yyP1->Retypes.Elemental);
        WriteText(" :");
        NewLine();
    }
        return;

    case kValRetypes:
    case kValReshapes: {
        WriteText("VAL ");
        CodeType(yyP1->ValRetypes.Type);
        WriteSym(yyP1->ValRetypes.Sym);
        WriteText(" RETYPES ");
        CodeExpr(yyP1->ValRetypes.Expr);
        WriteText(" :");
        NewLine();
    }
        return;

    case kDefProc:
    case kInlineDefProc: {
        WriteText("PROC ");
        WriteSym(yyP1->DefProc.Sym);
        WriteText("(");
        CodeFormals(yyP1->DefProc.Formals);
        WriteText(")");
        Indent();
        Code(yyP1->DefProc.Process);
        Outdent();
        WriteText(":");
        NewLine();
    }
        return;

    case kDeclType:
        if (Tree_IsType(yyP1->DeclType.Type, kUserDataTypes)) {
            {
                WriteText("PROTOCOL ");
                WriteSym(yyP1->DeclType.Type->UserDataTypes.Sym);
                WriteText(" IS ");
                CodeUserType(yyP1->DeclType.Type, ';');
                WriteText(":");
                NewLine();
            }
            return;
        }
        return;

    case kDecl: {
        CodeDeclList(yyP1->Decl.IdList);
    }
        return;

    case kDefSeqPro: {
        WriteText("PROTOCOL ");
        WriteSym(yyP1->DefSeqPro.Sym);
        WriteText(" IS ");
        Code(yyP1->DefSeqPro.SeqProList);
        WriteText(":");
        NewLine();
    }
        return;

    case kDefTagPro: {
        WriteText("PROTOCOL ");
        WriteSym(yyP1->DefTagPro.Sym);
        Indent();
        WriteText("CASE ");
        Indent();
        Code(yyP1->DefTagPro.TagProList);
        Outdent();
        Outdent();
        WriteText(":");
        NewLine();
    }
        return;

    case kDefFunc:
    case kInlineDefFunc: {
        CodeUserType(yyP1->DefFunc.TypeList, ',');
        WriteText("FUNCTION ");
        WriteSym(yyP1->DefFunc.Sym);
        WriteText("(");
        CodeFormals(yyP1->DefFunc.Formals);
        WriteText(")");
        Indent();
        Code(yyP1->DefFunc.Valof->Valof.SpecList);
        WriteText("VALOF");
        Indent();
        Code(yyP1->DefFunc.Valof->Valof.Process);
        WriteText("RESULT ");
        Code(yyP1->DefFunc.Valof->Valof.ExprList);
        Outdent();
        Outdent();
        WriteText(":");
        NewLine();
    }
        return;

    case kDefIsFunc:
    case kInlineDefIsFunc: {
        CodeUserType(yyP1->DefIsFunc.TypeList, ',');
        WriteText("FUNCTION ");
        WriteSym(yyP1->DefIsFunc.Sym);
        WriteText("(");
        CodeFormals(yyP1->DefIsFunc.Formals);
        WriteText(")");
        WriteText(" IS ");
        Code(yyP1->DefIsFunc.ExprList);
        WriteText(":");
        NewLine();
    }
        return;

    case kReplicator: {
        WriteSym(yyP1->Replicator.Sym);
        WriteText(" = ");
        CodeExpr(yyP1->Replicator.From);
        WriteText(" FOR ");
        CodeExpr(yyP1->Replicator.For);
    }
        return;

    case kNoTagPro:
        return;

    case kATagPro:
        if (yyP1->ATagPro.SeqProList->Kind == kNoSeqPro) {
            {
                WriteSym(yyP1->ATagPro.Sym);
                NewLine();
                Code(yyP1->ATagPro.Next);
            }
            return;
        }
        {
            WriteSym(yyP1->ATagPro.Sym);
            WriteText("; ");
            Code(yyP1->ATagPro.SeqProList);
            NewLine();
            Code(yyP1->ATagPro.Next);
        }
        return;

    case kStart: {
        Code(yyP1->Start.Process);
        NewLine();
        WriteText("");
    }
        return;

    case kAny: {
        WriteText("ANY ");
    }
        return;

    case kNamed: {
        WriteSym(yyP1->Named.Sym);
        WriteText(" ");
    }
        return;

    case kSimple: {
        CodeUserType(yyP1->Simple.Type, ';');
    }
        return;

    case kCounted: {
        CodeUserProtocol(yyP1, yyP1->Counted.Type);
    }
        return;

    case kASeqPro:
        if (yyP1->ASeqPro.Next->Kind == kNoSeqPro) {
            {
                Code(yyP1->ASeqPro.Protocol);
            }
            return;
        }
        {
            Code(yyP1->ASeqPro.Protocol);
            WriteText("; ");
            Code(yyP1->ASeqPro.Next);
        }
        return;

    case kAnExpr:
        if (yyP1->AnExpr.Next->Kind == kNoExpr) {
            {
                CodeComplexExpr(yyP1->AnExpr.Expr, ExprType(yyP1->AnExpr.Expr), ',');
            }
            return;
        }
        {
            CodeComplexExpr(yyP1->AnExpr.Expr, ExprType(yyP1->AnExpr.Expr), ',');
            WriteText(", ");
            Code(yyP1->AnExpr.Next);
        }
        return;

    case kNoCase:
        return;

    case kACase: {
        Code(yyP1->ACase.SpecList);
        SemiSep(yyP1->ACase.ExprList);
        Indent();
        Code(yyP1->ACase.Process);
        Outdent();
        Code(yyP1->ACase.Next);
    }
        return;

    case kAssign: {
        Code(yyP1->Assign.SpecList);
        Code(yyP1->Assign.Lval);
        WriteText(" := ");
        Code(yyP1->Assign.Rval);
        NewLine();
    }
        return;

    case kAlt: {
        Code(yyP1->Alt.SpecList);
        COND_Write(yyP1->Alt.Pri, "PRI ");
        WriteText("ALT");
        Indent();
        Code(yyP1->Alt.AltList);
        Outdent();
    }
        return;

    case kAltRep: {
        Code(yyP1->AltRep.SpecList);
        COND_Write(yyP1->AltRep.Pri, "PRI ");
        WriteText("ALT");
        Code(yyP1->AltRep.Replicator);
        Indent();
        Code(yyP1->AltRep.AltList);
        Outdent();
    }
        return;

    case kInput: {
        Code(yyP1->Input.SpecList);
        CodeElemental(yyP1->Input.Element);
        WriteText(" ? ");
        SemiSep(yyP1->Input.ExprList);
        NewLine();
    }
        return;

    case kOutput: {
        Code(yyP1->Output.SpecList);
        CodeElemental(yyP1->Output.Element);
        WriteText(" ! ");
        SemiSep(yyP1->Output.ExprList);
        NewLine();
    }
        return;

    case kCaseIn: {
        Code(yyP1->CaseIn.SpecList);
        CodeElemental(yyP1->CaseIn.Element);
        WriteText(" ? ");
        WriteText("CASE");
        Indent();
        Code(yyP1->CaseIn.CaseList);
        Outdent();
    }
        return;

    case kAfter: {
        Code(yyP1->After.SpecList);
        CodeElemental(yyP1->After.Element);
        WriteText(" ? ");
        WriteText("AFTER ");
        CodeExpr(yyP1->After.Expr);
        NewLine();
    }
        return;

    case kSeq: {
        Code(yyP1->Seq.SpecList);
        WriteText("SEQ");
        Indent();
        Code(yyP1->Seq.ProcList);
        Outdent();
    }
        return;

    case kSeqRep: {
        Code(yyP1->SeqRep.SpecList);
        WriteText("SEQ ");
        Code(yyP1->SeqRep.Replicator);
        Indent();
        Code(yyP1->SeqRep.Process);
        Outdent();
    }
        return;

    case kPar: {
        Code(yyP1->Par.SpecList);
        COND_Write(yyP1->Par.PType == xxPriPar, "PRI ");
        COND_Write(yyP1->Par.PType == xxPlacedPar, "PLACED ");
        WriteText("PAR");
        Indent();
        Code(yyP1->Par.ProcList);
        Outdent();
    }
        return;

    case kParRep: {
        Code(yyP1->ParRep.SpecList);
        COND_Write(yyP1->ParRep.PType == xxPriPar, "PRI ");
        COND_Write(yyP1->ParRep.PType == xxPlacedPar, "PLACED ");
        WriteText("PAR ");
        Code(yyP1->ParRep.Replicator);
        Indent();
        Code(yyP1->ParRep.Process);
        Outdent();
    }
        return;

    case kProcessor: {
        Code(yyP1->Processor.SpecList);
        WriteText("PROCESSOR ");
        CodeExpr(yyP1->Processor.Expr);
        WriteText(" ");
        WriteId(yyP1->Processor.Name);
        NewLine();
        Indent();
        Code(yyP1->Processor.Process);
        Outdent();
    }
        return;

    case kIf: {
        Code(yyP1->If.SpecList);
        WriteText("IF");
        Indent();
        Code(yyP1->If.ChoiceList);
        Outdent();
    }
        return;

    case kIfRep: {
        Code(yyP1->IfRep.SpecList);
        WriteText("IF ");
        Code(yyP1->IfRep.Replicator);
        Indent();
        Code(yyP1->IfRep.ChoiceList);
        Outdent();
    }
        return;

    case kCase: {
        Code(yyP1->Case.SpecList);
        WriteText("CASE ");
        Code(yyP1->Case.Selector);
        Indent();
        Code(yyP1->Case.ChoiceList);
        Outdent();
    }
        return;

    case kWhile: {
        Code(yyP1->While.SpecList);
        WriteText("WHILE ");
        CodeExpr(yyP1->While.Expr);
        Indent();
        Code(yyP1->While.Process);
        Outdent();
    }
        return;

    case kSkip: {
        Code(yyP1->Skip.SpecList);
        WriteText("SKIP");
        NewLine();
    }
        return;

    case kStop: {
        Code(yyP1->Stop.SpecList);
        WriteText("STOP");
        NewLine();
    }
        return;

    case kCCode: {
        Code(yyP1->CCode.SpecList);
        WriteText("SKIP -- ");
        WriteStrRef(yyP1->CCode.Code);
        NewLine();
    }
        return;

    case kInstance: {
        Code(yyP1->Instance.SpecList);
        WriteSym(yyP1->Instance.Sym);
        WriteText("(");
        Code(yyP1->Instance.ExprList);
        WriteText(")");
        NewLine();
    }
        return;

    case kNullProcess: {
        Code(yyP1->NullProcess.SpecList);
    }
        return;

    case kNoAlt:
        return;

    case kAnAlt: {
        Code(yyP1->AnAlt.SpecList);
        Code(yyP1->AnAlt.Guard);
        Code(yyP1->AnAlt.Next);
    }
        return;

    case kANewAlt: {
        Code(yyP1->ANewAlt.SpecList);
        Code(yyP1->ANewAlt.AltType);
        Code(yyP1->ANewAlt.Next);
    }
        return;

    case kAltInput:
        if (yyP1->AltInput.Expr->Kind == kConst) {
            {
                if (!((yyP1->AltInput.Expr->Const.Value.Number == true)))
                    goto try_rule_54;
                {
                    Code(yyP1->AltInput.Input);
                    Indent();
                    Code(yyP1->AltInput.Process);
                    Outdent();
                }
            }
            return;
        try_rule_54:;
        }
        {
            CodeExpr(yyP1->AltInput.Expr);
            WriteText(" & ");
            Code(yyP1->AltInput.Input);
            Indent();
            Code(yyP1->AltInput.Process);
            Outdent();
        }
        return;

    case kAltTimer:
        if (yyP1->AltTimer.Expr->Kind == kConst) {
            {
                if (!((yyP1->AltTimer.Expr->Const.Value.Number == true)))
                    goto try_rule_56;
                {
                    Code(yyP1->AltTimer.After);
                    Indent();
                    Code(yyP1->AltTimer.Process);
                    Outdent();
                }
            }
            return;
        try_rule_56:;
        }
        {
            CodeExpr(yyP1->AltTimer.Expr);
            WriteText(" & ");
            Code(yyP1->AltTimer.After);
            Indent();
            Code(yyP1->AltTimer.Process);
            Outdent();
        }
        return;

    case kAltCaseIn:
        if (yyP1->AltCaseIn.Expr->Kind == kConst) {
            {
                if (!((yyP1->AltCaseIn.Expr->Const.Value.Number == true)))
                    goto try_rule_58;
                {
                    Code(yyP1->AltCaseIn.CaseIn);
                }
            }
            return;
        try_rule_58:;
        }
        {
            CodeExpr(yyP1->AltCaseIn.Expr);
            WriteText(" & ");
            Code(yyP1->AltCaseIn.CaseIn);
        }
        return;

    case kNoInput: {
        CodeExpr(yyP1->NoInput.Expr);
        WriteText(" & SKIP ");
        Indent();
        Code(yyP1->NoInput.Process);
        Outdent();
    }
        return;

    case kNoChoice:
        return;

    case kAChoice: {
        Code(yyP1->AChoice.SpecList);
        Code(yyP1->AChoice.ExprList);
        Indent();
        Code(yyP1->AChoice.Process);
        Outdent();
        Code(yyP1->AChoice.Next);
    }
        return;

    case kANewIf: {
        Code(yyP1->ANewIf.SpecList);
        Code(yyP1->ANewIf.IfType);
        Code(yyP1->ANewIf.Next);
    }
        return;

    case kNoProcess:
        return;

    case kAProcess: {
        Code(yyP1->AProcess.Process);
        Code(yyP1->AProcess.Next);
    }
        return;

    case kPrototypeFunc:
        return;

    case kPrototypeProc:
        return;

    case kParFrame:
        return;

    case kCallFrame:
        return;
    }

    {
        CodeExpr(yyP1);
    }
    return;

    ;
}

static void CodeDeclList(tTree yyP2)
{
    if (yyP2->Kind == kNoId) {
        return;
    }
    if (yyP2->Kind == kAnId) {
        {
            CodeDecl(SymbolType(yyP2->AnId.Sym), yyP2->AnId.Sym);
            CodeDeclList(yyP2->AnId.Next);
        }
        return;
    };
}

static void CodeDecl(tTree yyP4, tSymbol yyP3)
{
    if (Tree_IsType(yyP4, kUserStructTypes)) {
        {
            CodeDeclFields(yyP3, yyP4->UserStructTypes.FieldList);
        }
        return;
    }
    {
        CodeType(yyP4);
        WriteSym(yyP3);
        WriteFields(/*yyP3*/);
        WriteText(":");
        NewLine();
    }
    return;

    ;
}

static void CodeDeclFields(tSymbol yyP6, tTree yyP5)
{
    if (yyP5->Kind == kNoField) {
        return;
    }
    if (yyP5->Kind == kAField) {
        {
            PushField(yyP5->AField.Sym);
            CodeDecl(yyP5->AField.Type, yyP6);
            PopField();
            CodeDeclFields(yyP6, yyP5->AField.Next);
        }
        return;
    };
}

static void CodeAbbrev(tTree yyP8, tTree yyP7)
{
    if (Tree_IsType(yyP7, kUserStructTypes)) {
        {
            CodeAbbrevFields(yyP8, yyP7->UserStructTypes.FieldList);
        }
        return;
    }
    if (yyP8->Kind == kIs) {
        {
            CodeType(yyP7);
            WriteSym(yyP8->Is.Sym);
            WriteText(" IS ");
            CodeElemental(yyP8->Is.Elemental);
            WriteText(":");
            NewLine();
        }
        return;
    }
    if (yyP8->Kind == kVal) {
        {
            WriteText("VAL ");
            CodeType(yyP7);
            WriteSym(yyP8->Val.Sym);
            WriteText(" IS ");
            CodeExpr(yyP8->Val.Expr);
            WriteText(":");
            NewLine();
        }
        return;
    };
}

static void CodeAbbrevFields(tTree yyP10, tTree yyP9)
{
    if (yyP9->Kind == kNoField) {
        return;
    }
    if (yyP9->Kind == kAField) {
        {
            PushField(yyP9->AField.Sym);
            CodeAbbrev(yyP10, yyP9->AField.Type);
            PopField();
            CodeAbbrevFields(yyP10, yyP9->AField.Next);
        }
        return;
    };
}

static void CodeFormals(tTree yyP11)
{
    if (Tree_IsType(yyP11, kNoFormal)) {
        return;
    }
    if (yyP11->Kind == kAFormal) {
        if (Tree_IsType(yyP11->AFormal.Next, kNoFormal)) {
            {
                CodeFormal(yyP11, yyP11->AFormal.Type);
            }
            return;
        }
        {
            CodeFormal(yyP11, yyP11->AFormal.Type);
            WriteText(",");
            CodeFormals(yyP11->AFormal.Next);
        }
        return;
    };
}

static void CodeFormal(tTree yyP13, tTree yyP12)
{
    if (Tree_IsType(yyP12, kUserStructTypes)) {
        {
            CodeFormalFields(yyP13, yyP12->UserStructTypes.FieldList);
        }
        return;
    }
    {
        CodeBy(yyP13->AFormal.By);
        CodeType(yyP12);
        WriteSym(yyP13->AFormal.Sym);
        WriteFields();
    }
    return;

    ;
}

static void CodeFormalFields(tTree yyP15, tTree yyP14)
{
    if (yyP14->Kind == kNoField) {
        return;
    }
    if (yyP14->Kind == kAField) {
        if (yyP14->AField.Next->Kind == kNoField) {
            {
                PushField(yyP14->AField.Sym);
                CodeFormal(yyP15, yyP14->AField.Type);
                PopField();
            }
            return;
        }
        {
            PushField(yyP14->AField.Sym);
            CodeFormal(yyP15, yyP14->AField.Type);
            PopField();
            WriteText(",");
            CodeFormalFields(yyP15, yyP14->AField.Next);
        }
        return;
    };
}

static void CodeComplexExpr(tTree yyP18, tTree yyP17, char yyP16)
{
    if (Tree_IsType(yyP17, kUserStructTypes)) {
        {
            CodeExprFields(yyP18, yyP17->UserStructTypes.FieldList, yyP16);
        }
        return;
    }
    {
        CodeExpr(yyP18);
    }
    return;

    ;
}

static void CodeExprFields(tTree yyP21, tTree yyP20, char yyP19)
{
    if (yyP21->Kind == kElementalExpr) {
        if (yyP21->ElementalExpr.Elemental->Kind == kUserLiteral) {
            {
                Code(yyP21->ElementalExpr.Elemental->UserLiteral.ExprList);
            }
            return;
        }
    }
    if (yyP20->Kind == kNoField) {
        return;
    }
    if (yyP20->Kind == kAField) {
        if (yyP20->AField.Next->Kind == kNoField) {
            {
                PushField(yyP20->AField.Sym);
                CodeComplexExpr(yyP21, yyP20->AField.Type, yyP19);
                PopField();
            }
            return;
        }
        {
            PushField(yyP20->AField.Sym);
            CodeComplexExpr(yyP21, yyP20->AField.Type, yyP19);
            PopField();
            WriteChar(yyP19);
            CodeExprFields(yyP21, yyP20->AField.Next, yyP19);
        }
        return;
    };
}

static void CodeUserProtocol(tTree yyP23, tTree yyP22)
{
    if (yyP23->Kind == kCounted) {
        if (Tree_IsType(yyP22, kUserStructTypes)) {
            {
                CodeUserProtocolFields(yyP23, yyP22->UserStructTypes.FieldList);
            }
            return;
        }
        {
            CodeType(yyP23->Counted.Length);
            WriteText("::");
            CodeType(yyP22);
        }
        return;
    };
}

static void CodeUserProtocolFields(tTree yyP25, tTree yyP24)
{
    if (yyP24->Kind == kNoField) {
        return;
    }
    if (yyP24->Kind == kAField) {
        if (yyP24->AField.Next->Kind == kNoField) {
            {
                CodeUserProtocol(yyP25, yyP24->AField.Type);
            }
            return;
        }
        {
            CodeUserProtocol(yyP25, yyP24->AField.Type);
            WriteText(";");
            CodeUserProtocolFields(yyP25, yyP24->AField.Next);
        }
        return;
    };
}

static void SemiSep(tTree yyP26)
{
    if (yyP26->Kind == kAnExpr) {
        if (yyP26->AnExpr.Next->Kind == kNoExpr) {
            {
                CodeComplexExpr(yyP26->AnExpr.Expr, ExprType(yyP26->AnExpr.Expr), ';');
            }
            return;
        }
        {
            CodeComplexExpr(yyP26->AnExpr.Expr, ExprType(yyP26->AnExpr.Expr), ';');
            WriteText("; ");
            SemiSep(yyP26->AnExpr.Next);
        }
        return;
    }
    {
        PassFailed("SemiSep");
    }
    return;

    ;
}

static void CodeExpr(tTree yyP27)
{
    int lpindent, valindent;
    if (Tree_IsType(yyP27, kStringElement)) {
        {
            if (!((IsArrayType(ExprType(yyP27)))))
                goto try_rule_1;
            {
                if (!((IsConstExpr(yyP27))))
                    goto try_rule_1;
                {
                    WriteText("\"");
                    WriteOccStr((char *)(yyP27->StringElement.CA), CalcTypeSize(ExprType(yyP27)));
                    WriteText("\"");
                }
            }
        }
        return;
    try_rule_1:;
    }
    if (yyP27->Kind == kElementalExpr) {
        {
            if (!((IsArrayType(ExprType(yyP27->ElementalExpr.Elemental)))))
                goto try_rule_2;
            {
                if (!((IsConstExpr(yyP27))))
                    goto try_rule_2;
                {
                    WriteText("[");
                    CodeConstArray(ExprType(yyP27->ElementalExpr.Elemental),
                                   yyP27->ElementalExpr.Elemental->Elemental.CA);
                    WriteText("]");
                }
            }
        }
        return;
    try_rule_2:;
    }
    if (yyP27->Kind == kStringSubscript) {
        {
            if (!((IsConstExpr(yyP27))))
                goto try_rule_3;
            {
                CodeConst(ExprType(yyP27), ValConstExpr(yyP27));
            }
        }
        return;
    try_rule_3:;

        {
            CodeExpr(yyP27->StringSubscript.Next);
            WriteText("[");
            CodeExpr(yyP27->StringSubscript.Expr);
            WriteText("]");
        }
        return;
    }
    if (yyP27->Kind == kStringRange) {
        {
            WriteText("[");
            CodeExpr(yyP27->StringRange.Next);
            WriteText(" FROM ");
            CodeExpr(yyP27->StringRange.From);
            WriteText(" FOR ");
            CodeExpr(yyP27->StringRange.For);
            WriteText("]");
        }
        return;
    }
    if (yyP27->Kind == kConvert) {
        {
            WriteText("(");
            CodeType(yyP27->Convert.Type);
            Code(yyP27->Convert.Expr);
            WriteText(")");
        }
        return;
    }
    if (Tree_IsType(yyP27, kExpr)) {
        {
            if (!((IsConstExpr(yyP27))))
                goto try_rule_7;
            {
                CodeConst(ExprType(yyP27), ValConstExpr(yyP27));
            }
        }
        return;
    try_rule_7:;
    }

    switch (yyP27->Kind) {
    case kValof: {
        SetIndent(lpindent);
        WriteText("( ");
        SetIndent(valindent);
        Code(yyP27->Valof.SpecList);
        WriteText("VALOF");
        Indent();
        Code(yyP27->Valof.Process);
        WriteText("RESULT ");
        Code(yyP27->Valof.ExprList);
        Outdent();
        ClearIndent(valindent);
        WriteText(")");
        ClearIndent(lpindent);
    }
        return;

    case kBinary: {
        WriteText("(");
        Code(yyP27->Binary.Lop);
        WriteText(" ");
        CodeOp(yyP27->Binary.Op);
        WriteText(" ");
        Code(yyP27->Binary.Rop);
        WriteText(")");
    }
        return;

    case kUnary: {
        WriteText("(");
        CodeOp(yyP27->Unary.Op);
        WriteText(" ");
        Code(yyP27->Unary.Expr);
        WriteText(")");
    }
        return;

    case kFuncCall: {
        WriteSym(yyP27->FuncCall.Sym);
        WriteText("(");
        Code(yyP27->FuncCall.ExprList);
        WriteText(")");
    }
        return;

    case kDefault: {
        WriteText("ELSE");
    }
        return;

    case kElementalExpr: {
        CodeElemental(yyP27->ElementalExpr.Elemental);
    }
        return;

    case kRound: {
        WriteText("(");
        CodeType(yyP27->Round.Type);
        WriteText("ROUND ");
        Code(yyP27->Round.Expr);
        WriteText(")");
    }
        return;

    case kTrunc: {
        WriteText("(");
        CodeType(yyP27->Trunc.Type);
        WriteText("TRUNC ");
        Code(yyP27->Trunc.Expr);
        WriteText(")");
    }
        return;

    case kCountArray: {
        CodeComplexExpr(yyP27, ExprType(yyP27->CountArray.Expr), ';');
    }
        return;

    case kUnBound:
        return;

    case kNoExpr:
        return;
    }

    {
        fprintf(stderr, "Fell Through CodeExpr with -\n");
        WriteTreeNode(stderr, yyP27);
        NewLine();
    }
    return;

    ;
}

static void CodeElemental(tTree yyP28)
{
    if (yyP28->Kind == kTableSubscript) {
        {
            if (!((IsConstExpr(yyP28))))
                goto try_rule_1;
            {
                CodeConst(ExprType(yyP28), ValConstExpr(yyP28));
            }
        }
        return;
    try_rule_1:;

        {
            if (!((IsConstExpr(yyP28))))
                goto try_rule_2;
            {
                CodeConst(ExprType(yyP28), ValConstExpr(yyP28));
            }
        }
        return;
    try_rule_2:;

        {
            CodeElemental(yyP28->TableSubscript.Next);
            WriteText("[");
            CodeExpr(yyP28->TableSubscript.Expr);
            WriteText("]");
        }
        return;
    }
    if (Tree_IsType(yyP28, kTable)) {
        {
            WriteText("[");
            Code(yyP28->Table.ExprList);
            WriteText("]");
        }
        return;
    }
    if (yyP28->Kind == kTableRange) {
        {
            WriteText("[");
            CodeElemental(yyP28->TableRange.Next);
            WriteText(" FROM ");
            CodeExpr(yyP28->TableRange.From);
            WriteText(" FOR ");
            CodeExpr(yyP28->TableRange.For);
            WriteText("]");
        }
        return;
    }
    if (Tree_IsType(yyP28, kIdentifier)) {
        {
            WriteSym(yyP28->Identifier.Sym);
            WriteFields();
        }
        return;
    }
    if (yyP28->Kind == kSubscript) {
        {
            if (!((Tree_IsType(ElementalType(yyP28->Subscript.Next), kUserStructTypes))))
                goto try_rule_7;
            {
                CodeElemental(yyP28->Subscript.Next);
                WriteText(".#.");
                CodeExpr(yyP28->Subscript.Expr);
            }
        }
        return;
    try_rule_7:;

        {
            CodeElemental(yyP28->Subscript.Next);
            WriteText("[");
            CodeExpr(yyP28->Subscript.Expr);
            WriteText("]");
        }
        return;
    }
    if (yyP28->Kind == kRange) {
        {
            WriteText("[");
            CodeElemental(yyP28->Range.Next);
            WriteText(" FROM ");
            CodeExpr(yyP28->Range.From);
            WriteText(" FOR ");
            CodeExpr(yyP28->Range.For);
            WriteText("]");
        }
        return;
    };
}

static void CodeConst(tTree yyP30, tValue yyP29)
{

    switch (yyP30->Kind) {
    case kInt64:
    case kUserInt64: {
        WritetInt(yyP29.Number, true);
        WriteText("(INT64)");
    }
        return;

    case kInt:
    case kUserInt: {
        WritetInt(yyP29.Number, false);
    }
        return;

    case kInt16:
    case kUserInt16: {
        WritetInt(yyP29.Number, false);
        WriteText("(INT16)");
    }
        return;

    case kInt32:
    case kUserInt32: {
        WritetInt(yyP29.Number, false);
        WriteText("(INT32)");
    }
        return;

    case kReal32:
    case kUserReal32: {
        WriteReal(yyP29);
        WriteText("(REAL32)");
    }
        return;

    case kReal64:
    case kUserReal64: {
        WriteReal(yyP29);
        WriteText("(REAL64)");
    }
        return;

    case kByte:
    case kUserByte: {
        WriteByte(yyP29.Number);
    }
        return;

    case kBool:
    case kUserBool: {
        WriteBool(yyP29.Number);
    }
        return;
    }

    {
        fprintf(stderr, "Fell Through CodeConst with -\n");
        WriteTreeNode(stderr, yyP30);
        NewLine();
    }
    return;

    ;
}

static void CodeBy(tTree yyP31)
{
    if (yyP31->Kind == kByVal) {
        {
            WriteText("VAL ");
        }
        return;
    }
    if (yyP31->Kind == kByRef) {
        return;
    };
}

static void CodeOp(tTree yyP32)
{

    switch (yyP32->Kind) {
    case kLess: {
        WriteText("<");
    }
        return;

    case kGreater: {
        WriteText(">");
    }
        return;

    case kLessEqual: {
        WriteText("<=");
    }
        return;

    case kGreaterEqual: {
        WriteText(">=");
    }
        return;

    case kEqual: {
        WriteText("=");
    }
        return;

    case kNotEqual: {
        WriteText("<>");
    }
        return;

    case kAdd: {
        WriteText("+");
    }
        return;

    case kSubtract: {
        WriteText("-");
    }
        return;

    case kMultiply: {
        WriteText("*");
    }
        return;

    case kDivide: {
        WriteText("/");
    }
        return;

    case kRem: {
        WriteText("\\");
    }
        return;

    case kBitAnd: {
        WriteText("/\\");
    }
        return;

    case kBitOr: {
        WriteText("\\/");
    }
        return;

    case kBitEor: {
        WriteText("><");
    }
        return;

    case kBitNot: {
        WriteText("~");
    }
        return;

    case kLeftShift: {
        WriteText("<<");
    }
        return;

    case kRightShift: {
        WriteText(">>");
    }
        return;

    case kSize: {
        WriteText("SIZE ");
    }
        return;

    case kPlus: {
        WriteText(" PLUS ");
    }
        return;

    case kMinus: {
        WriteText(" MINUS ");
    }
        return;

    case kTimes: {
        WriteText(" TIMES ");
    }
        return;

    case kAfterOp: {
        WriteText(" AFTER ");
    }
        return;

    case kAnd: {
        WriteText(" AND ");
    }
        return;

    case kOr: {
        WriteText(" OR ");
    }
        return;

    case kNot: {
        WriteText(" NOT ");
    }
        return;
    }

    ;
}

void CodeType(tTree yyP33)
{
    if (yyP33 == NULL) {
        {
            WriteText("NoType");
        }
        return;
    }

    switch (yyP33->Kind) {
    case kUserStructTypes:
    case kUserDataTypes:
    case kUserRecord:
    case kUserPackedRecord:
    case kUserUnion:
    case kUserChanRecord: {
        WriteSym(yyP33->UserStructTypes.Sym);
        WriteText(" ");
    }
        return;

    case kInt:
    case kUserInt: {
        WriteText("INT ");
    }
        return;

    case kInt16:
    case kUserInt16: {
        WriteText("INT16 ");
    }
        return;

    case kInt32:
    case kUserInt32: {
        WriteText("INT32 ");
    }
        return;

    case kInt64:
    case kUserInt64: {
        WriteText("INT64 ");
    }
        return;

    case kReal32:
    case kUserReal32: {
        WriteText("REAL32 ");
    }
        return;

    case kReal64:
    case kUserReal64: {
        WriteText("REAL64 ");
    }
        return;

    case kBool:
    case kUserBool: {
        WriteText("BOOL ");
    }
        return;

    case kByte:
    case kUserByte: {
        WriteText("BYTE ");
    }
        return;

    case kChan:
        if (yyP33->Chan.Protocol->Kind == kSimple) {
            {
                WriteText("CHAN OF ");
                CodeType(yyP33->Chan.Protocol->Simple.Type);
            }
            return;
        }
        {
            WriteText("CHAN OF ");
            Code(yyP33->Chan.Protocol);
        }
        return;

    case kTimer: {
        WriteText("TIMER ");
    }
        return;

    case kArray:
    case kUserArray: {
        WriteText("[");
        Code(yyP33->Array.Expr);
        WriteText("]");
        CodeType(yyP33->Array.Type);
    }
        return;
    }

    ;
}

static void CodeUserType(tTree yyP35, char yyP34)
{
    if (Tree_IsType(yyP35, kUserStructTypes)) {
        {
            CodeTypeFields(yyP35->UserStructTypes.FieldList, yyP34);
        }
        return;
    }
    if (yyP35->Kind == kAType) {
        if (yyP35->AType.Next->Kind == kNoType) {
            {
                CodeUserType(yyP35->AType.Type, yyP34);
            }
            return;
        }
        {
            CodeUserType(yyP35->AType.Type, yyP34);
            WriteChar(yyP34);
            CodeUserType(yyP35->AType.Next, yyP34);
        }
        return;
    }
    if (Tree_IsType(yyP35, kArray)) {
        {
            WriteText("[");
            Code(yyP35->Array.Expr);
            WriteText("]");
            CodeUserType(yyP35->Array.Type, yyP34);
        }
        return;
    }
    {
        CodeType(yyP35);
    }
    return;

    ;
}

static void CodeTypeFields(tTree yyP37, char yyP36)
{
    if (yyP37->Kind == kNoField) {
        return;
    }
    if (yyP37->Kind == kAField) {
        if (yyP37->AField.Next->Kind == kNoField) {
            {
                CodeUserType(yyP37->AField.Type, yyP36);
            }
            return;
        }
        {
            CodeUserType(yyP37->AField.Type, yyP36);
            WriteChar(yyP36);
            CodeTypeFields(yyP37->AField.Next, yyP36);
        }
        return;
    };
}

static void CodeConstArray(tTree yyP39, tConstArray yyP38)
{
    if (Tree_IsType(yyP39, kArray)) {
        if (Tree_IsType(yyP39->Array.Type, kArray)) {
            {

                {
                    int i, sz;
                    sz = CalcTypeSize(yyP39->Array.Type);
                    for (i = 0; i < ValConstInt(yyP39->Array.Expr); ++i) {
                        if (i)
                            WriteChar(',');
                        WriteStr("[");
                        CodeConstArray(yyP39->Array.Type, yyP38 + i * sz);
                        WriteStr("]");
                    }
                }
            }
            return;
        }
        {

            {
                int i;
                int sz = CalcTypeSize(yyP39->Array.Type);

                for (i = 0; i < ValConstInt(yyP39->Array.Expr); ++i) {
                    if (i)
                        WriteChar(',');
                    CodeConst(yyP39->Array.Type,
                              ReadConstArray(yyP39->Array.Type, yyP38 + (sz * i)));
                }
            }
        }
        return;
    };
}
