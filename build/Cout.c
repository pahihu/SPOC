/* Emit C declarations, frames, processes, and entry points. */

#include "Cout.h"
#include <stdio.h>
#include "Tree.h"

/*{{{  includes*/
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "Scanner.h"
#include "Errors.h"
#include "CompilerMemory.h"
#include "Symbol.h"
#include "Transform.h"
#include "Fopenenv.h"
#include "TypeChk.h"
/*}}}*/
/*{{{  statics*/
extern bool cgdebug;

static bool NL = false;
static tPosition POS = {0, 0, NULL};
static int indent = 0;
static int line_count = 0;
static char *outname; /* base name of generated file */
static tTree CurProc;
extern FILE *yyf;
static _Noreturn void PassFailed(const char *routine);
extern void Code(tTree);

static int CurrentLabel;

static char M_MAIN[] = "<<MAIN>>";
static int S_MAIN = sizeof(M_MAIN) - 1;
static char M_HEADER[] = "<<HEADER>>";
static int S_HEADER = sizeof(M_HEADER) - 1;
static char M_CODE[] = "<<CODE>>";
static int S_CODE = sizeof(M_CODE) - 1;
static char M_NAME[] = "<<NAME>>";
static int S_NAME = sizeof(M_NAME) - 1;
static char M_PROTOTYPES[] = "<<PROTOTYPES>>";
static int S_PROTOTYPES = sizeof(M_PROTOTYPES) - 1;
static char M_SWITCHES[] = "<<SWITCHES>>";
static int S_SWITCHES = sizeof(M_SWITCHES) - 1;
static char M_PARAMETERS[] = "<<PARAMETERS>>";
static int S_PARAMETERS = sizeof(M_PARAMETERS) - 1;
static char M_DEBUG[] = "<<DEBUG>>";
static int S_DEBUG = sizeof(M_DEBUG) - 1;
static char M_SERVERWS[] = "<<SERVERWS>>";
static int S_SERVERWS = sizeof(M_SERVERWS) - 1;

static char PRM[] = "Param";         /* base name of parameters to library units */
static char DIM[] = "_Dim";          /* hidden dimension extension */
static char CHK[] = "CHK";           /* name of checking macro */
static char RNGCHK[] = "RNGCHK";     /* name of checking macro */
static char RNGCHKLB[] = "RNGCHKLB"; /* name of checking macro */
static char RNGCHKUB[] = "RNGCHKUB"; /* name of checking macro */
static char ASSIGN[] = "ASSIGN";     /* name of array copying macro */
static char MSG_ASM[] = "MSG_ASM";
static char MSG_ARM[] = "MSG_ARM";
static char MSG_AIM[] = "MSG_AIM";
static char MSG_CITL[] = "MSG_CITL";
static char CHK_SWITCH[][20] = {"CHECK_CONVERSIONS", "CHECK_INTERNALS", "CHECK_ARRAYS",
                                "CHECK_RANGES"};
static char ERR_MODES[][20] = {"TERMINATE_ON_ERROR", "CONTINUE_ON_ERROR", "STOPP_ON_ERROR"};

static char M_SPOC_ISERVER[] = "spoc.iserver";
static int S_SPOC_ISERVER = sizeof(M_SPOC_ISERVER) - 1;

eErrorModes ErrorMode = xxTerminateOnError;

/*}}}*/
/*{{{  static void ShowPosition()*/
#define SetPosition(P) POS = P

static void ShowPosition()
{
    if (IS_Mode(xxOccamLines)) {
        if (POS.File != NULL) {
            if (IS_Mode(xxLinesAsComments)) {
                fprintf(yyf, "/*line %4d \"", POS.Line);
                WriteString(yyf, POS.File);
                fprintf(yyf, "\"*/ ");
            } else {
                fprintf(yyf, "#line %4d \"", POS.Line);
                WriteString(yyf, POS.File);
                fprintf(yyf, "\"\n");
            }
        }
    }
}

/*}}}*/
/*{{{  output control*/

static int output_text = true;

/*{{{  static void DoNL()*/
static void DoNL()
{
    if (NL == true) {
        int i;
        ShowPosition();
        NL = false;
        for (i = 0; i < indent; i++)
            fputc(' ', yyf);
    }
    output_text = true;
}

/*}}}*/
static void Indent()
{
    if (!NL)
        fputc('\n', yyf);
    NL = true;
    indent += 2;
    line_count = 0;
}

static void Outdent()
{
    if (!NL)
        fputc('\n', yyf);
    NL = true;
    indent -= 2;
    line_count = 0;
}

static void BigIndent()
{
    if (!NL)
        fputc('\n', yyf);
    NL = true;
    indent += 10;
    line_count = 0;
}

static void BigOutdent()
{
    if (!NL)
        fputc('\n', yyf);
    NL = true;
    indent -= 10;
    line_count = 0;
}

static void NewLine()
{
    if (!NL)
        fputc('\n', yyf);
    NL = true;
    line_count = 0;
}

static void BlankLine()
{
    NewLine();
    fputc('\n', yyf);
}

static void ResetIndent()
{
    NL = false;
    indent = 0;
}

#define CONDWrite(b, s)                                                                            \
    {                                                                                              \
        if (b)                                                                                     \
            WriteText(s);                                                                          \
    }
#define COND(b, s)                                                                                 \
    {                                                                                              \
        if (b)                                                                                     \
            s;                                                                                     \
    }

#define MAX_CONSTS_LINE (20)

#define WriteInt(a)                                                                                \
    {                                                                                              \
        DoNL();                                                                                    \
        fprintf(yyf, "%d", (int)a);                                                                \
    }

#define WriteReal(a)                                                                               \
    {                                                                                              \
        DoNL();                                                                                    \
        fprintf(yyf, "%.*e", a.RNumber.p, a.RNumber.n);                                            \
    }
#define WriteByte(a)                                                                               \
    {                                                                                              \
        DoNL();                                                                                    \
        fprintf(yyf, "\'\\x%02x\'", (unsigned char)a);                                             \
    }
#define WriteBool(a)                                                                               \
    {                                                                                              \
        DoNL();                                                                                    \
        fputs((a) ? "true" : "false", yyf);                                                        \
    }
#define WriteStr(a)                                                                                \
    {                                                                                              \
        DoNL();                                                                                    \
        strlen(a);                                                                                 \
        fputs(a, yyf);                                                                             \
    }
#define WriteChar(a)                                                                               \
    {                                                                                              \
        DoNL();                                                                                    \
        fputc((char)a, yyf);                                                                       \
    }

#define GenLabel() WriteLabel(NewLabel())
#define NewLabel() (++CurrentLabel)
#define WriteLabel(l)                                                                              \
    { /*Big*/                                                                                      \
        Outdent();                                                                                 \
        DoNL();                                                                                    \
        fprintf(yyf, "CASE(%d):  ", (int)l); /*Big*/                                               \
        Indent();                                                                                  \
    }
#define WriteLabelValue(l) WriteInt(l)

#define WriteText(a)                                                                               \
    {                                                                                              \
        DoNL();                                                                                    \
        fputs(a, yyf);                                                                             \
    }

#define WriteId(s)                                                                                 \
    {                                                                                              \
        DoNL();                                                                                    \
        WriteIdent(yyf, s);                                                                        \
    }

#define WarnNotImp(P, S) ErrorMessageI(xxNotImplemented, xxWarning, P, xxString, S)
#define WNYI(S, P)                                                                                 \
    MessageI("C transformation not implemented for ", xxError, P, xxString, Tree_NodeName[S->Kind])

#define WriteOccSym(s)                                                                             \
    {                                                                                              \
        DoNL();                                                                                    \
        WriteIdent(yyf, Symbol(s).Id);                                                             \
    }

/*{{{  void WriteSymSuffix(tSymbol s)*/
void WriteSymSuffix(tSymbol s)
{
    if (Tree_IsType(SymbolKind(s), kPrototypeFunc)) {
        tIdent Id = SymbolKind(s)->PrototypeFunc.Module;
        if (Id != NoIdent) {
            fputc('_', yyf);
            WriteIdent(yyf, Id);
        }
    } else if (Tree_IsType(SymbolKind(s), kPrototypeProc)) {
        tIdent Id = SymbolKind(s)->PrototypeProc.Module;
        if (Id != NoIdent) {
            fputc('_', yyf);
            WriteIdent(yyf, Id);
        }
    } else if (Symbol(s).Depth == 0) {
        fprintf(yyf, "_%s", outname);
    } else
        fprintf(yyf, "_%d", s);
}

/*}}}*/
/*{{{  void WriteStrRef(tStringRef r)*/
static void WriteStrRef(tStringRef r)
{
#define IsPrintable(c) (((c) >= ' ') && ((c) <= '~'))
    char *temp;
    int len = LengthSt(r);

    DoNL();
    if ((temp = (char *)malloc((len == 0) ? 1 : len + 1)) == NULL)
        PassFailed("Out of heap");
    else {
        int i;

        StGetString(r, temp);

        for (i = 0; i < len; i++) {
            char c = temp[i];

            if (c == '"')
                fprintf(yyf, "\\\"");
            else if (c == '\\')
                fprintf(yyf, "\\\\");
            else if (c == '\'')
                fprintf(yyf, "\\'");
            else if (c == '\?')
                fprintf(yyf, "\\?");
            else if (IsPrintable(c))
                fputc(c, yyf);
            else if (c == 13)
                fprintf(yyf, "\\r");
            else if (c == 10)
                fprintf(yyf, "\\n");
            else if (c == '\t')
                fprintf(yyf, "\\t");
            else
                fprintf(yyf, "\\x%02x", c);
        }
        free(temp);
    }
}

/*}}}*/
/*{{{  void WriteStaticSym(tSymbol sym)*/
void WriteStaticSym(tSymbol sym)
{
    tStringRef r = GetStringRef(Symbol(sym).CId);
    char *temp;
    int len = LengthSt(r);

    DoNL();

    if ((temp = (char *)malloc((len == 0) ? 1 : len + 1)) == NULL)
        PassFailed("Out of heap");
    else {
        int i;

        StGetString(r, temp);

        for (i = 0; i < len; i++) {
            char c = temp[i];

            if (c == '.')
                fprintf(yyf, "_");
            else
                fputc(c, yyf);
        }
        free(temp);
        WriteSymSuffix(sym);
    }
}

/*}}}*/
/*{{{  void WritetInt(tInt val,bool int64)*/
void WritetInt(tInt val, bool int64)
{
    char str[24];
    int len = 0;
    bool hex = (val > 1000000);

#ifndef SUPPORT_INT64
    int64 = false;
#endif
    if (!IS_Mode(xxSupportINT64))
        int64 = false;

    /* need these to represent MOSTNEG INT correctly in C */
    if (val == MOSTNEGINT32) {
        fprintf(yyf, "MOSTNEGINT32");
        return;
    }
    if (val == MOSTNEGINT64) {
        fprintf(yyf, "MOSTNEGINT64");
        return;
    }

    if (hex) {
        int digits = (int64) ? 16 : 8;
        char hexdigits[] = "0123456789ABCDEF";

        while (len < digits) {
            str[len++] = hexdigits[val & 15];
            val = val >> 4;
        }
        while (len > 1 && str[len - 1] == '0')
            --len;

        fprintf(yyf, "0x");
    } else {
        bool neg = (val < 0);
        tInt value = (neg) ? -val : val;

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
    if (int64 && len > 8)
        fprintf(yyf, "LL");
}

/*}}}*/
/*{{{  static void WriteSym(int s)*/
static void WriteSym(int s)
{
    DoNL();
    WriteIdent(yyf, Symbol(s).CId);
    WriteSymSuffix(s);
}

/*}}}*/

/*}}}*/
/*{{{  access to back list in IfType*/
#define BackIfType(I) I->IfType.BackIfType
#define BackChoiceList(I) I->IfType.BackChoiceList
/*}}}*/
/*{{{  Specification handling */
#define TypeDepth(T) (T->Type.D)
#define IsTopLevel(S) (Symbol(S).Depth == 0)

#define NeedsUnion(PL) (PL->ProcList.SLC > 1)
#define NeedsStruct(P) (P->Process.SpecList->SpecList.DCL > 0)

typedef struct {
    tIdent Id;
    tIdent PrefixId;
    bool newSpec;
} tSpec;

static uint32_t SpecExtent = 0;
static tSpec *SpecTable = NULL;
static int SpecLevel;

#define CurSpec() SpecTable[SpecLevel]

/* OpenSSpec opens a structure scope if we are in a union and we
   need a new level. The current scope is then a union only if
   we were in a union before and we did not open a structure.  */

#define OpenSSpec(S, b) (!OpenSpec((S) && (b), "struct") && (S))

/* OpenUSpec opens a union scope if we are in a structure and we
   need a new level. The current scope is then a union if we 
   were in a union before or if we just opened a union.        */

#define OpenUSpec(S, b) (OpenSpec(!(S) && (b), "union") || (S))

void InitSpec()
{
    if (SpecExtent == 0) {
        SpecExtent = 20;
        SpecTable = CompilerArray(SpecExtent, sizeof(*SpecTable));
    }
    SpecLevel = 0;

    CurSpec().Id = NoIdent;
    CurSpec().PrefixId = NoIdent;
}

bool OpenSpec(bool b, char *name)
{
    tIdent id = CurSpec().Id;
    tIdent pfid = CurSpec().PrefixId;

    if (b) {
        id = UniqueId(toupper(name[0]));

        if (pfid) {
            pfid = PrefixId(pfid, id, '.');
        } else
            pfid = id;

        WriteStr(name);
        NewLine();
        WriteStr("{");
        NewLine();
        Indent();
        output_text = false;
    }

    if (++SpecLevel >= SpecExtent)
        SpecTable = GrowCompilerArray(SpecTable, &SpecExtent, sizeof(*SpecTable));
    CurSpec().PrefixId = pfid;
    CurSpec().Id = id;
    CurSpec().newSpec = b;

    return (b);
}

void CloseSpec(void)
{
    if (CurSpec().newSpec) {
        if (!output_text) {
            WriteStr("INT _P_dummy;");
            NewLine();
        }
        Outdent();
        WriteStr("} ");
        WriteId(CurSpec().Id);
        WriteStr(";");
        NewLine();
    }
    SpecLevel--;
}

/*}}}*/
/*{{{  Blocks*/
static uint32_t BlockExtent = 0;
static bool *BlockTable = NULL;
static int BlockLevel;

#define CurBlock BlockTable[BlockLevel]

void InitBlocks()
{
    if (BlockExtent == 0) {
        BlockExtent = 20;
        BlockTable = CompilerArray(BlockExtent, sizeof(*BlockTable));
    }
    BlockLevel = 0;
    indent = 0;
}

#define DoBlock()                                                                                  \
    {                                                                                              \
        if (!CurBlock) {                                                                           \
            CurBlock = true;                                                                       \
            WriteStr("{");                                                                         \
            Indent();                                                                              \
            NewLine();                                                                             \
        }                                                                                          \
    }

void OpenBlock(bool b)
{
    if (++BlockLevel >= BlockExtent)
        BlockTable = GrowCompilerArray(BlockTable, &BlockExtent, sizeof(*BlockTable));
    CurBlock = b;
}

void CloseBlock(void)
{
    if (CurBlock) {
        Outdent();
        WriteStr("}");
        NewLine();
    }
    BlockLevel--;
}

/*}}}*/
/*{{{  static int CalcDepth(tSymbol ThisSym)*/
static int CalcDepth(tSymbol ThisSym)
{
    tSymbol S = CalcParent(SymbolKind(ThisSym));
    int D = 0;
    if (S == NoSymbol)
        return 0;
    while (Symbol(S).Depth > 0) {
        if (Tree_IsType(SymbolKind(S), kDefProc))
            S = SymbolKind(S)->DefProc.Parent;
        else if (Tree_IsType(SymbolKind(S), kPrototypeProc))
            S = SymbolKind(S)->PrototypeProc.Parent;
        else if (Tree_IsType(SymbolKind(S), kDefAFunc))
            S = SymbolKind(S)->DefAFunc.Parent;
        else
            Message("Parent is not PROC or FUNCTION", xxFatal, NoPosition);
        D++;
    }
    if (Tree_IsType(SymbolKind(ThisSym), kDefProc) || Tree_IsType(SymbolKind(ThisSym), kDefFunc))
        D++;
    return D;
}

/*}}}*/
static bool MainHasServerChannels(tTree entry)
{
    if (!Tree_IsType(entry, kDefProc))
        return false;

    /* For the accepted entry signatures, only the two- and three-parameter
       forms receive server channels. CodeMainEntryParameters validates them. */
    tTree formals = entry->DefProc.Formals;
    return formals->Kind == kAFormal && formals->AFormal.Next->Kind == kAFormal;
}

/*{{{  static void DoSubstitutions(FILE *inf,char *filename, tTree Root)*/
static void DoSubstitutions(FILE *inf, tTree Root)
{
    DoNL();

    while (!feof(inf)) {
        char *bp, buff[128];

        bp = fgets(buff, 128, inf);
        if (bp == NULL)
            break;
        while (*bp) {
            if (strncmp(bp, M_MAIN, S_MAIN) == 0)
            /*{{{  insert OuterProc name*/
            {
                bp += S_MAIN;
                if (!IS_Mode(xxLibrary)) {
                    WriteSym(TreeRoot->Start.OuterProc);
                }
            }
            /*}}}*/
            else if (strncmp(bp, M_PARAMETERS, S_PARAMETERS) == 0)
            /*{{{  insert parameters to outermost proc*/
            {
                bp += S_PARAMETERS;
                if (!IS_Mode(xxLibrary)) {
                    Indent();
                    CodeMainEntryParameters(SymbolKind(TreeRoot->Start.OuterProc));
                    Outdent();
                }
            }
            /*}}}*/
            else if (strncmp(bp, M_SWITCHES, S_SWITCHES) == 0)
            /*{{{  insert selected switches*/
            {
                int i;

                bp += S_SWITCHES;

                if (IS_Mode(xxLibrary)) {
                    WriteStr("#define LIBRARY_UNIT");
                    NewLine();
                }
#if __SIZEOF_POINTER__ == 8
                WriteStr("#define BYTES_PER_WORD 8");
                NewLine();
#else
                WriteStr("#define BYTES_PER_WORD 4");
                NewLine();
#endif

                if (!IS_Mode(xxSupportINT64)) {
                    WriteStr("#define NO_INT64");
                    NewLine();
                }

                WriteStr("#define ");
                WriteStr(ERR_MODES[ErrorMode]);
                NewLine();

                for (i = xxCheckConversions; i <= xxCheckRanges; i++)
                    if (IS_Mode(i)) {
                        WriteStr("#define ");
                        WriteStr(CHK_SWITCH[i - xxCheckConversions]);
                        NewLine();
                    }

                if (!IS_Mode(xxOccamDebug)) {
                    WriteStr("#define NO_DEBUG");
                    NewLine();
                }
                WriteStr("#define FASTGOTOS");
                NewLine();
                if (IS_Mode(xxSimulatedServer) && !IS_Mode(xxLibrary)) {
                    tTree entry = SymbolKind(Root->Start.OuterProc);
                    if (MainHasServerChannels(entry)) {
                        WriteStr(IsASEntry(entry) ? "#define USE_SPOC_ASERVER"
                                                  : "#define USE_SPOC_ISERVER");
                        NewLine();
                    }
                }
                if (IS_Mode(xxLittleEndian)) {
                    WriteStr("#define SOURCE LITTLE");
                    NewLine();
                } else {
                    WriteStr("#define SOURCE BIG");
                    NewLine();
                }
                if (IS_Mode(xxCallF90)) {
                    WriteStr("#define CALL_NAG_F90");
                    NewLine();
                }
            }
            /*}}}*/
            else if (strncmp(bp, M_NAME, S_NAME) == 0)
            /*{{{  insert name*/
            {
                bp += S_NAME;
                WriteStr(outname);
            }
            /*}}}*/
            else if (strncmp(bp, M_HEADER, S_HEADER) == 0)
            /*{{{  insert structure declarations*/
            {
                tTree T;

                bp += S_HEADER;

                T = Root->Start.CGNext;
                while (T != NoTree)
                    T = GenTypeDef(T);

                T = Root->Start.CGNext;
                while (T != NoTree) {
                    InitSpec();
                    T = GenDeclStruct(T);
                }
                GenStatics(Root);
            }

            /*}}}*/
            else if (strncmp(bp, M_CODE, S_CODE) == 0)
            /*{{{  insert generated code*/
            {
                tTree T;

                bp += S_CODE;

                T = Root->Start.CGNext;
                while (T != NoTree)
                    T = GenCode(T);
            }
            /*}}}*/
            else if (strncmp(bp, M_PROTOTYPES, S_PROTOTYPES) == 0)
            /*{{{  insert prototypes*/
            {
                tTree T;

                bp += S_PROTOTYPES;
                if (IS_Mode(xxLibrary)) {
                    Indent();
                    T = Root->Start.CGNext;
                    while (T != NoTree) {
                        T = GenCPrototype(T);
                    }
                }
                Outdent();
            }
            /*}}}*/
            else if (strncmp(bp, M_DEBUG, S_DEBUG) == 0)
            /*{{{  insert debug*/
            {
                tSymbol S;
                bp += S_DEBUG;

                if (IS_Mode(xxOccamDebug)) {
                    WriteStr("#ifndef NO_DEBUG");
                    NewLine();
                    WriteStr("#undef SETSCOPE");
                    NewLine();
                    WriteStr("#define NUMSYMS ");
                    WriteInt(OccSymSize);
                    NewLine();
                    /*{{{  generate Symbols table*/
                    WriteStr("static char *Symbols[NUMSYMS]={\"");
                    for (S = 1; S <= OccSymSize; S++) {
                        WriteOccSym(S);
                        if (S == OccSymSize)
                            WriteStr("\"};") else WriteStr("\",\"");
                    }
                    NewLine();
                    /*}}}*/
                    /*{{{  generate Kinds table*/
                    WriteStr("static int Kinds[NUMSYMS]={");
                    for (S = 1; S <= OccSymSize; S++) {

                        WriteInt(MapKinds(SymbolKind(S), SymbolType(S), S));
                        if (S == OccSymSize)
                            WriteStr("};") else WriteStr(",");
                    }
                    NewLine();
                    /*}}}*/
                    /*{{{  generate Scopes table*/
                    WriteStr("static int Scopes[NUMSYMS]={");
                    for (S = 1; S <= OccSymSize; S++) {
                        WriteInt(Symbol(S).Scope - 1);
                        if (S == OccSymSize)
                            WriteStr("};") else WriteStr(",");
                    }
                    NewLine();
                    /*}}}*/
                    /*{{{  generate Depths table*/
                    WriteStr("static int Depths[NUMSYMS]={");
                    for (S = 1; S <= OccSymSize; S++) {
                        WriteInt(CalcDepth(S));
                        if (S == OccSymSize)
                            WriteStr("};") else WriteStr(",");
                    }
                    NewLine();
                    /*}}}*/
                    /*{{{  generate Types table*/
                    WriteStr("static char *Types[NUMSYMS]={\"");
                    for (S = 1; S <= OccSymSize; S++) {
                        OccCodeType(SymbolType(S));
                        if (S == OccSymSize)
                            WriteStr("\"};") else WriteStr("\",\"");
                    }
                    NewLine();
                    /*}}}*/
                    WriteStr("#include \"Debug.h\"");
                    NewLine();
                    /*{{{  ShowValue function*/
                    WriteStr("static void *ShowValue(void *FP, int S)");
                    NewLine();
                    WriteStr("{ switch(S)");
                    Indent();
                    WriteStr("{");
                    Indent();
                    for (S = 1; S <= OccSymSize; S++) {
                        WriteStr("case ");
                        WriteInt(S - 1);
                        WriteStr(": ");
                        if (MapKinds(SymbolKind(S), SymbolType(S), S) > 0 &&
                            Symbol(S).Id != NoIdent)
                            GenShowValue(SymbolKind(S), SymbolType(S), S);
                        WriteStr(" break;");
                        NewLine();
                    }
                    Outdent();
                    WriteStr("}");
                    Outdent();
                    WriteStr("}");
                    NewLine();
                    /*}}}*/
                    /*{{{  DEBUGOCCAM function*/
                    WriteStr("static void DEBUGOCCAM()");
                    NewLine();
                    WriteStr("{");
                    Indent();
                    WriteStr("Show(MODE,CFP);");
                    NewLine();
                    WriteStr("DEBUGDONE();");
                    Outdent();
                    WriteStr("}");
                    NewLine();
                    /*}}}*/
                    WriteStr("#endif");
                    NewLine();
                }
            }
            /*}}}*/
            else
                do
                    fputc(*bp++, yyf);
                while (*bp && *bp != '<');
        }
    }

    if (ferror(inf) || fclose(inf))
        Message("Error reading template file", xxFatal, NoPosition);
}

void DoGenCodeOnly(tTree Root)
{
    tTree T;

    InitSpec();
    T = Root->Start.CGNext;
    while (T != NoTree)
        T = GenCode(T);
}

/*}}}*/
/*{{{  static FILE *OpenTemplate(char *name)*/
static FILE *OpenTemplate(char *name)
{
    return (fopenenv(name, "r", OSEARCH, ODEFAULT_LIB, NULL));
}

/*}}}*/
/*{{{  void OutputC(f,t,createc)*/
void OutputC(char *name, tTree Root)
{
    FILE *savef = yyf;
    FILE *inf;
    char *template = "Occam2C.c";

    inf = OpenTemplate(template);
    if (inf == NULL)
        MessageI("Cannot open file ", xxFatal, NoPosition, xxString, template);

    yyf = stdout;
    if (strcmp(name, "-") != 0) {
        char *dot = strrchr(name, '.');
        char *slash = strrchr(name, '/');

        if (slash == NULL)
            slash = strrchr(name, '\\');

        if ((yyf = fopen(name, "w")) == NULL)
            MessageI("Cannot open file ", xxFatal, NoPosition, xxString, name);
        if (dot != NULL)
            *dot = 0;
        if (slash == NULL)
            outname = name;
        else
            outname = ++slash;
    } else
        outname = "";

    if (!IS_Mode(xxLibrary)) {
        if (Tree_IsType(Symbol(Root->Start.OuterProc).Kind, kDefProc))
            Symbol(Root->Start.OuterProc).Kind->DefProc.isPar = true;
        else
            Message("Outermost subroutine must be a PROC", xxFatal,
                    Symbol(Root->Start.OuterProc).Kind->DefProc.Pos);
    }
    ResetIndent();
    if (cgdebug)
        DoGenCodeOnly(Root);
    else
        DoSubstitutions(inf, Root);
    if (ferror(yyf))
        Message("Error writing output file", xxFatal, NoPosition);
    if (yyf != stdout)
        if (fclose(yyf))
            Message("Error writing output file", xxFatal, NoPosition);
    if (IS_Mode(xxLibrary)) {
        tTree T;
        char *tname = (char *)malloc(strlen(outname) + 10);

        if (!tname)
            Message("Out of Heap", xxFatal, NoPosition);
        strcpy(tname, outname);
        strcat(tname, ".t");
        if ((yyf = fopen(tname, "w")) == NULL)
            MessageI("Cannot open file ", xxFatal, NoPosition, xxString, tname);

        SetPosition(NoPosition);
        ResetIndent();
        T = Root->Start.CGNext;
        while (T != NoTree) {
            T = GenOccPrototypes(T);
        }

        if (ferror(yyf) || fclose(yyf))
            Message("Error writing output file", xxFatal, NoPosition);
    }
    /*{{{  if (cgdebug)*/
    if (cgdebug) {
        tTree T;

        yyf = stdout;

        T = Root->Start.CGNext;
        fprintf(yyf, "\nCodeGenerator Debug\n");

        while (T != NoTree) {
            T = GenCGDebug(T);
        }
    }
    /*}}}*/
    yyf = savef;
}

/*}}}*/
/*{{{  void WriteCCode(tStringRef S, tPosition P, int scope)*/
void WriteCCode(tStringRef S, tPosition P, int scope)
{
    int l = LengthSt(S);
    int i = 0;
    char *str = (char *)malloc((l == 0) ? 1 : l + 1);
    StGetString(S, str);
    while (i < l) {
        if (str[i] == '$') {
            tSymbol Sym;
            int start = ++i;
            while (isalnum(str[i]) || (str[i] == '.'))
                i++;
            Sym = LookupSymbolInScope(MakeIdent(&str[start], i - start), P, scope);
            AddVUsage(Sym, xxLRead);
            CShowSym(Symbol(Sym).Kind, Sym);
        } else
            WriteChar(str[i++]);
    }
    free(str);
}

/*}}}*/
/*{{{  void MarkCCodeUsage(tStringRef S, tPosition P, int scope)*/
void MarkCCodeUsage(tStringRef S, tPosition P, int scope)
{
    int l = LengthSt(S);
    int i = 0;
    char *str = (char *)malloc((l == 0) ? 1 : l + 1);
    StGetString(S, str);
    while (i < l) {
        if (str[i] == '$') {
            tSymbol Sym;
            int start = ++i;
            while (isalnum(str[i]) || (str[i] == '.'))
                i++;
            Sym = LookupSymbolInScope(MakeIdent(&str[start], i - start), P, scope);
            AddVUsage(Sym, xxLRead);
        } else
            ++i;
    }
    free(str);
}

/*}}}*/
/*{{{  Priority Defs.*/
#define HIPRI 0
#define LOPRI 1

/*}}}*/
/*{{{  static bool IsDuplicatedPrototype(tSymbol ThisSym)*/
static bool IsDuplicatedPrototype(tSymbol ThisSym)
{
    tSymbol S = 1;
    tIdent M = CalcModule(SymbolKind(ThisSym));
    while (S <= ThisSym) {
        if ((M != NoIdent) && (SymbolKind(S) != NULL) && (Symbol(S).Id == Symbol(ThisSym).Id) &&
            (CalcModule(SymbolKind(S)) == M) && (CalcUsage(SymbolKind(S)) == xxUsed))
            break;
        S++;
    }
    return (S != ThisSym);
}

/*}}}*/
/*{{{  static bool IsDuplicatedHeader(tSymbol ThisSym)*/
static bool IsDuplicatedHeader(tSymbol ThisSym)
{
    tSymbol S = 1;
    tStringRef H = CalcHeader(SymbolKind(ThisSym));
    while (S <= ThisSym) {
        if ((SymbolKind(S) != NULL) && IsPrototype(SymbolKind(S)) &&
            (CalcHeader(SymbolKind(S)) == H) && (CalcUsage(SymbolKind(S)) == xxUsed))
            break;
        S++;
    }
    return (S != ThisSym);
}

/*}}}*/
/*{{{  static void WriteModuleHeaderName(tStringRef St)*/
static void WriteModuleHeaderName(tStringRef St)
{
    int len = LengthSt(St);
    char *temp = (char *)malloc(len + 5);

    if (temp == NULL)
        Message("Out of heap", xxFatal, NoPosition);
    else {
        int i = len - 1;
        StGetString(St, temp);

        while (i > 1 && temp[i] != '.')
            --i;
        if (i)
            temp[i] = 0;
        strcat(temp, ".hdr");

        WriteStr(temp);
    }
}

/*}}}*/

static _Noreturn void PassFailed(const char *routine)
{
    (void)fprintf(stderr, "Error: module Cout, routine %s failed\n", routine);
    exit(EXIT_FAILURE);
}

static void GenWS(tSymbol yyP1);
static void GenProtoFormals(tTree yyP3, int yyP2);
static void GenProtoArrayFormal(tTree yyP5, int yyP4);
static void GenParentRef(tTree yyP7, tSymbol yyP6);
static void GenDeclFormals(tTree yyP9, bool yyP8);
static void GenDeclArrayFormal(tTree yyP12, tSymbol yyP11, bool yyP10);
static void GenDeclProc(tTree P, bool yyP13);
static void GenDeclList(tTree T, bool yyP14);
static void GenDeclGuard(tTree yyP16, bool yyP15);
static void GenDeclAltTypeOuter(tTree yyP18, bool yyP17);
static void GenDeclAltTypeInner(tTree yyP19);
static void GenDeclAltList(tTree yyP20);
static void GenDeclAltRep(tTree yyP21);
static void GenNLRepState(tTree yyP22);
static void GenDeclSpecs(tTree yyP23);
static void GenDeclNLSpec(tTree yyP24);
static void GenDeclSym(tTree yyP27, tSymbol yyP26, bool yyP25);
static void GenDeclArraySym(tTree yyP29, tSymbol yyP28);
static bool IsZeroSizeType(tTree yyP30);
static bool NeedsSpecs(tTree yyP31);
static bool NeedsSplit(tTree yyP32);
static void GenDeclNLIdList(tTree yyP34, tTree yyP33);
static void GenSpecState(tTree yyP35);
static int CountAbbrev(tTree yyP38);
static int CountIdList(tTree yyP39);
static int CountDecl(tTree yyP40);
static void GenProcHead(tTree DP);
static void GenProcEntry(tTree DP);
static void GenProcTail(tTree DP);
static void GenFuncHead(tTree DF);
static void GenFuncEntry(tTree DF);
static void GenFuncExit(tTree DF);
static void GenFuncTail(tTree DF);
static bool GenFormals(tTree yyP43, bool yyP42);
static void GenArrayFormal(tTree yyP46, tSymbol yyP45, bool yyP44);
static void GenNLFormals(tTree yyP47);
static void GenNLArrayFormal(tTree yyP49, tSymbol yyP48);
static bool AnyNLFormals(tTree yyP50);
static void GenMVFormals(tTree yyP53, int yyP52, bool yyP51);
static void GenMVFResult(tTree yyP55, int yyP54);
static bool NeedsChain(tTree yyP56);
static bool UsesFreeVars(tTree yyP57);
static bool HasReadUsage(tParUsage yyP58);
static bool HasWriteUsage(tParUsage yyP59);
static void GenProcess(tTree yyP60);
static void GenProcList(tTree yyP61);
static void GenParList(tTree yyP63, int yyP62);
static void GenParProc(tTree yyP67, tSymbol yyP66, int yyP65, tTree yyP64);
static void GenPlacedList(tTree yyP70, tSymbol yyP69, tTree yyP68);
static void GenPlaced(tTree yyP73, tSymbol yyP72, tTree yyP71);
static void CodePlacedExpr(tTree EX, tSymbol yyP75, tTree yyP74);
static void GenParProcParam(tTree yyP80, tTree yyP79, tIdent yyP78, tSymbol yyP77, tTree yyP76);
static void GenEnableAltType(tTree yyP81);
static void GenEnableAltList(tTree yyP82);
static void GenEnableGuard(tTree yyP83);
static void GenDisableAltType(tTree yyP84);
static void GenDisableAltList(tTree yyP85);
static void GenDisableGuard(tTree yyP87, int yyP86);
static void GenAssignRepsAltType(tTree yyP88);
static void GenAssignRepsAltList(tTree yyP89);
static tTree BuildRevSpecList(tTree yyP91, tTree yyP90);
static void GenCodeAltType(tTree yyP94, int yyP93, tTree yyP92);
static void GenCodeAltList(tTree yyP97, int yyP96, tTree yyP95);
static void GenCodeGuard(tTree yyP98);
static void GenIfType(tTree yyP100, int yyP99);
static void GenIfList(tTree yyP102, int yyP101);
static void GenIfTypeAtomic(tTree yyP104, bool yyP103);
static void GenIfListAtomic(tTree yyP107, tTree yyP106, bool yyP105);
static void GenCaseSwitches(tTree yyP109, bool yyP108);
static void GenCaseExprList(tTree yyP110);
static void GenCaseCode(tTree yyP112, int yyP111);
static void GenCaseAtomic(tTree yyP114, bool yyP113);
static void GenCaseInSwitches(tTree yyP115);
static void GenCaseInCode(tTree yyP118, tTree yyP117, int yyP116);
static void GenSetScope(tSymbol yyP119);
static void GenSetListScope(tTree yyP120);
static void GenLocalSpecs(tTree yyP121);
static void GenLocalSpec(tTree SP);
static void GenLocalRep(tTree yyP122);
static void GenLocalIdList(tTree yyP124, tTree yyP123);
static void GenLocalInits(tTree yyP125);
static void GenLocalInit(tTree SP);
static void GenInitUserType(tSymbol yyP128, tTree yyP127, tTree yyP126);
static void GenInitTable(tSymbol yyP131, int yyP130, tTree yyP129);
static void GenArrayTypeSize(tTree yyP132);
static void GenEmuRetype(tTree yyP136, tSymbol yyP135, tTree yyP134, tTree yyP133);
static void CodeRetypeSize(tTree yyP139, tSymbol yyP138, int yyP137);
static int RetypeSize(tTree yyP140);
static void GenInitChanList(tTree yyP141);
static void GenInitChanSubs(int yyP143, int yyP142);
static void GenInitChanArray(tTree yyP146, tSymbol yyP145, int yyP144);
static void GenInitChanArrayList(tTree yyP148, tTree yyP147);
static void GenInitIsArray(tSymbol yyP153, tTree yyP152, tTree yyP151, tSymbol yyP150,
                           tTree yyP149);
static void GenInitReArray(tSymbol yyP158, tTree yyP157, tTree yyP156, tSymbol yyP155,
                           tTree yyP154);
static void GenInitMissingDimensions(tSymbol yyP162, tTree yyP161, tTree yyP160, tTree yyP159);
static void GenArrayUnBoundSize(tTree yyP163);
static void GenResults(tTree yyP164);
static void GenResult(tTree yyP165);
static void GenResultTable(tSymbol yyP168, int yyP167, tTree yyP166);
static void GenEmuRetypeResult(tTree yyP172, tSymbol yyP171, tTree yyP170, tTree yyP169);
static int GenRepStart(tTree yyP173);
static void GenRepEnd(tTree yyP176, int yyP175, int yyP174);
static void GenAltIndex(tTree yyP177);
static void GenAltSelect(tTree yyP178);
static void GenForLoop(tTree yyP179);
static void GenForCheck(tTree yyP180);
static void CodeArrayExpr(tTree yyP182, bool yyP181);
static void CodeExpr(tTree yyP183);
static void CodeSizeOp(tTree yyP185, tTree yyP184);
static void CodeConstExpr(tTree yyP187, tValue yyP186);
static void CodeAssign(tTree yyP189, tTree yyP188);
static void CodeAssign2(tTree yyP191, tTree yyP190);
static void GenChkDims(tTree yyP195, tTree yyP194, tTree yyP193, tTree yyP192);
static void GenInstance(tTree DP, tTree yyP197, tIdent yyP196);
static void GenAtomicInstance(tSymbol yyP200, tTree yyP199, tTree yyP198);
static void GenNonAtomicInstance(tSymbol yyP204, tTree yyP203, tTree yyP202, tIdent yyP201);
static void GenCInstance(tSymbol yyP207, tTree yyP206, tTree yyP205);
static void GenCTemps(tTree yyP210, tTree yyP209, bool yyP208);
static void GenCParams(tTree yyP213, tTree yyP212, bool yyP211);
static void GenCResults(tTree yyP216, tTree yyP215, bool yyP214);
static void GenF90Instance(tSymbol yyP219, tTree yyP218, tTree yyP217);
static void GenF90Temps(tTree yyP222, tTree yyP221, int yyP220);
static void GenF90Inits(tTree yyP225, tTree yyP224, int yyP223);
static void GenF90DopeInits(tTree yyP230, tTree yyP229, tTree yyP228, int yyP227, int yyP226);
static void GenF90Params(tTree yyP234, tTree yyP233, int yyP232, bool yyP231);
static void GenF90CharParams(tTree yyP237, tTree yyP236, int yyP235);
static void GenF90Results(tTree yyP240, tTree yyP239, int yyP238);
static void GenArrayDimSize(tTree yyP242, tTree yyP241);
static void GenExtParams(tTree yyP246, tTree yyP245, tIdent yyP244, int yyP243);
static void GenExtArrayParams(tTree yyP251, tTree yyP250, tTree yyP249, tIdent yyP248, int yyP247);
static void GenIntParams(tTree yyP255, tTree yyP254, tIdent yyP253, tSymbol yyP252);
static void GenChain(tIdent yyP258, tSymbol yyP257, bool yyP256);
static void GenIntArrayParams(tTree yyP264, tTree yyP263, tSymbol yyP262, tTree yyP261,
                              tIdent yyP260, tSymbol yyP259);
static void GenFrameRef(tIdent yyP266, tSymbol yyP265);
static void GenFuncCall(tTree yyP269, tTree yyP268, tTree yyP267);
static void CodeMVFParams(tTree yyP272, bool yyP271, int yyP270);
static void CodeMVFTemps(tTree yyP274, int yyP273);
static void CodeMVFTempCopies(tTree yyP276, int yyP275);
static void GenParams(tTree yyP279, tTree yyP278, bool yyP277);
static void GenArrayParams(tTree yyP283, tTree yyP282, tTree yyP281, bool yyP280);
static void GenComma(bool yyP284);
static void GenTimerInput(tTree yyP285);
static void GenInput(tTree yyP287, tTree T, tTree yyP286);
static void GenInputToExpr(tTree yyP289, tTree yyP288);
static void GenOutput(tTree yyP292, tTree yyP291, tTree yyP290);
static void GenSeqProOutput(tTree yyP295, tTree yyP294, tTree yyP293);
static void GenSimpleOutput(tTree yyP298, tTree yyP297, tTree yyP296);
static void GenSimpleOutputOfExpr(tTree yyP301, tTree yyP300, tTree yyP299);
static void CodeElement(tTree yyP303, bool yyP302);
static void CodeChannelElement(tTree yyP305, bool yyP304);
static void GenArrayIndex(tSymbol yyP308, tTree yyP307, tTree yyP306);
static void GenElementSize(tTree yyP310, tTree yyP309);
static void GenArraySize(tSymbol yyP312, tTree yyP311);
static void CodeChkExpr(bool yyP317, bool yyP316, tTree yyP315, tSymbol yyP314, tTree yyP313);
static void CodeChkUBExpr(bool yyP323, bool yyP322, tTree yyP321, tTree yyP320, tSymbol yyP319,
                          tTree yyP318);
static void CodeChkLBExpr(bool yyP325, tTree yyP324);
static tSymbol GetElementSymbol(tTree yyP326);
static void CodeSym(tSymbol yyP330);
static void CodeIndirect(tSymbol yyP332, tTree yyP331);
static void CCodeTypeName(tTree yyP334, bool yyP333);
static void CCodeType(tTree yyP335);
static void CCodeTypeId(tTree yyP336);
static void CCodeTypeIdChkConst(tTree yyP338, tPosition yyP337);
static void OccCodeProtocol(tTree yyP340);
static void CodeOp(tTree yyP341);
static int PrimTypeSize(tTree yyP342);
static tTree GetPrimType(tTree yyP343);
static bool IsPrimType(tTree yyP344);
static bool IsTimer(tTree yyP345);
static bool IsAtomicProcess(tTree yyP346);
static bool IsBoundedType(tTree yyP350);
static bool IsByteArray(tTree yyP351);
static int CountArrayDims(tTree yyP352);
static void GenOccPrototypeFormals(tTree yyP354);
static bool IsSPChan(tTree yyP359);
static bool IsASChan(tTree yyP360);
static void GenStatic(tTree yyP362);
static void CodeConstArray(tTree yyP364, tConstArray yyP363);
static void GenStaticExpr(tTree yyP365);
static void GenStaticElement(tTree yyP367, int yyP366);
static void GenStaticExprList(tTree yyP368);
static void GenShowSizes(tTree yyP374, tSymbol yyP373, int yyP372);
static void GenShowTests(tTree yyP377, tSymbol yyP376, int yyP375);
static void GenShowSymRef(tTree yyP379, tSymbol yyP378);
static void GenShowSym(tTree yyP381, tSymbol yyP380);
static bool IsInlined(tTree yyP390);
static bool IsFieldExpr(tTree yyP391);
static int GetFieldOffset(tTree yyP393, tTree yyP392);
static bool IsMVFunction(tTree yyP397);
static bool IsNewSymbol(tSymbol yyP399);
static void BeginBlock(tTree yyP400);
static void EndBlock(tTree yyP401);
static void BeginAtomicBlock(tTree yyP404, tTree yyP403, bool yyP402);
static void EndAtomicBlock(tTree yyP405);

tTree GenTypeDef(tTree T)
{
    if (T->Kind == kStart) {
        return NoTree;
    }
    if (Tree_IsType(T, kDefProc)) {
        {
            WriteText("typedef struct SF_");
            WriteSym(T->DefProc.Sym);
            WriteText(" tSF_");
            WriteSym(T->DefProc.Sym);
            WriteText(";");
            NewLine();
            if (!((TreeRoot->Start.OuterProc != T->DefProc.Sym)))
                goto try_rule_2;
        }
        return T->DefProc.CGNext;
    try_rule_2:;

        {
            GenProcHead(T);
            WriteText(";");
            NewLine();
        }
        return T->DefProc.CGNext;
    }
    if (Tree_IsType(T, kDefFunc)) {
        {
            WriteText("typedef struct SF_");
            WriteSym(T->DefFunc.Sym);
            WriteText(" tSF_");
            WriteSym(T->DefFunc.Sym);
            WriteText(";");
            NewLine();
            if (!((TreeRoot->Start.OuterProc != T->DefFunc.Sym)))
                goto try_rule_4;
        }
        return T->DefFunc.CGNext;
    try_rule_4:;

        {
            GenFuncHead(T);
            WriteText(";");
            NewLine();
        }
        return T->DefFunc.CGNext;
    }
    if (T->Kind == kPrototypeProc) {
        {
            if (!((IsDuplicatedPrototype(T->PrototypeProc.Sym) || CalcUsage(T) != xxUsed)))
                goto try_rule_6;
        }
        return T->PrototypeProc.CGNext;
    try_rule_6:;

        {
            if (!((!IsDuplicatedHeader(T->PrototypeProc.Sym))))
                goto try_rule_7;
            {
                WriteText("#include \"");
                WriteModuleHeaderName(T->PrototypeProc.Pos.File);
                WriteText("\"");
                NewLine();
                if (!((false)))
                    goto try_rule_7;
            }
        }
        return T->PrototypeProc.CGNext;
    try_rule_7:;

        {
            if (!((T->DefAProc.U == xxUsed)))
                goto try_rule_8;
            {
                if (!((!IsAtomicProc(T))))
                    goto try_rule_8;
                {
                    WriteText("struct SF_");
                    WriteSym(T->PrototypeProc.Sym);
                    NewLine();
                    WriteText("{");
                    Indent();
                    WriteText("tHeader _Header;");
                    NewLine();
                    WriteText("void *Chain;");
                    NewLine();
                    GenProtoFormals(T->PrototypeProc.Formals, 0);
                    NewLine();
                    GenWS(T->PrototypeProc.Sym);
                    Outdent();
                    WriteText("};");
                    NewLine();
                }
            }
        }
        return T->PrototypeProc.CGNext;
    try_rule_8:;

        return T->PrototypeProc.CGNext;
    }
    if (T->Kind == kPrototypeFunc) {
        {
            if (!((IsDuplicatedPrototype(T->PrototypeFunc.Sym) || CalcUsage(T) != xxUsed)))
                goto try_rule_10;
        }
        return T->PrototypeFunc.CGNext;
    try_rule_10:;

        {
            if (!((!IsDuplicatedHeader(T->PrototypeFunc.Sym))))
                goto try_rule_11;
            {
                WriteText("#include \"");
                WriteModuleHeaderName(T->PrototypeFunc.Pos.File);
                WriteText("\"");
                NewLine();
            }
        }
        return T->PrototypeFunc.CGNext;
    try_rule_11:;

        return T->PrototypeFunc.CGNext;
    }
    if (T->Kind == kHCode) {
        return T->HCode.CGNext;
    }
    PassFailed("GenTypeDef");
}

static void GenWS(tSymbol yyP1)
{
    {
        tSymbol yyT;
        yyT = 0;
        if (yyP1 == yyT) {
            return;
        }
    }
    {
        WriteText("char WS[WS_");
        WriteSym(yyP1);
        WriteText("];");
        NewLine();
    }
    return;

    ;
}

static void GenProtoFormals(tTree yyP3, int yyP2)
{
    if (Tree_IsType(yyP3, kNoFormal)) {
        return;
    }
    if (yyP3->Kind == kAFormal) {
        {
            if (!((IsTimerType(yyP3->AFormal.Type))))
                goto try_rule_2;
            {
                GenProtoFormals(yyP3->AFormal.Next, yyP2 + 1);
            }
        }
        return;
    try_rule_2:;

        if (Tree_IsType(yyP3->AFormal.Type, kArray)) {
            {
                GenProtoArrayFormal(yyP3->AFormal.Type, yyP2);
                GenProtoFormals(yyP3->AFormal.Next, yyP2 + 1);
            }
            return;
        }
        if (Tree_IsType(yyP3->AFormal.Type, kUserStructTypes)) {
            {
                GenProtoArrayFormal(yyP3->AFormal.Type, yyP2);
                GenProtoFormals(yyP3->AFormal.Next, yyP2 + 1);
            }
            return;
        }
        if (yyP3->AFormal.By->Kind == kByVal) {
            {
                CCodeType(yyP3->AFormal.Type);
                WriteText(" ");
                WriteStr(PRM);
                WriteInt(yyP2);
                WriteText(";");
                NewLine();
                GenProtoFormals(yyP3->AFormal.Next, yyP2 + 1);
            }
            return;
        }
        if (yyP3->AFormal.By->Kind == kByRef) {
            {
                CCodeType(yyP3->AFormal.Type);
                WriteText(" *");
                WriteStr(PRM);
                WriteInt(yyP2);
                WriteText(";");
                NewLine();
                GenProtoFormals(yyP3->AFormal.Next, yyP2 + 1);
            }
            return;
        }
    }
    PassFailed("GenProtoFormals");
    ;
}

static void GenProtoArrayFormal(tTree yyP5, int yyP4)
{
    if (Tree_IsType(yyP5, kArray)) {
        if (yyP5->Array.Expr->Kind == kUnBound) {
            {
                GenProtoArrayFormal(yyP5->Array.Type, yyP4);
                WriteText("INT ");
                WriteStr(PRM);
                WriteInt(yyP4);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP5));
                WriteText(";");
                NewLine();
            }
            return;
        }
        {
            GenProtoArrayFormal(yyP5->Array.Type, yyP4);
        }
        return;
    }
    {
        if (!((IsChanType(yyP5))))
            goto try_rule_3;
        {
            CCodeType(yyP5);
            WriteText(" **");
            WriteStr(PRM);
            WriteInt(yyP4);
            WriteText(";");
            NewLine();
        }
    }
    return;
try_rule_3:;

    {
        CCodeType(yyP5);
        WriteText(" *");
        WriteStr(PRM);
        WriteInt(yyP4);
        WriteText(";");
        NewLine();
    }
    return;

    ;
}

tTree GenDeclStruct(tTree T)
{
    if (T->Kind == kStart) {
        return NoTree;
    }
    if (Tree_IsType(T, kDefProc)) {
        {
            WriteText("struct SF_");
            WriteSym(T->DefProc.Sym);
            NewLine();
            WriteText("{");
            NewLine();
            Indent();
            WriteText("tHeader _Header;");
            NewLine();
            GenParentRef(T, T->DefProc.Sym);
            WriteText(" *Chain;");
            NewLine();
            GenDeclFormals(T->DefProc.Formals, IsAtomicProc(T) && !IsParProc(T));
            GenDeclProc(T->DefProc.Process, false);
            Outdent();
            WriteText("};");
            NewLine();
        }
        return T->DefProc.CGNext;
    }
    if (Tree_IsType(T, kDefFunc)) {
        {
            WriteText("struct SF_");
            WriteSym(T->DefFunc.Sym);
            NewLine();
            WriteText("{");
            NewLine();
            Indent();
            WriteText("tHeader _Header;");
            NewLine();
            GenParentRef(T, T->DefFunc.Sym);
            WriteText(" *Chain;");
            NewLine();
            GenDeclFormals(T->DefFunc.Formals, true);
            GenDeclSpecs(T->DefFunc.Valof->Valof.SpecList);
            GenDeclProc(T->DefFunc.Valof->Valof.Process, false);
            Outdent();
            WriteText("};");
            NewLine();
        }
        return T->DefFunc.CGNext;
    }
    if (Tree_IsType(T, kDefAFunc)) {
        return T->DefAFunc.CGNext;
    }
    if (Tree_IsType(T, kDefAProc)) {
        return T->DefAProc.CGNext;
    }
    if (T->Kind == kHCode) {
        return T->HCode.CGNext;
    }
    PassFailed("GenDeclStruct");
}

static void GenParentRef(tTree yyP7, tSymbol yyP6)
{
    if (Tree_IsType(yyP7, kDefProc)) {
        {
            if (!((!IsTopLevel(yyP6))))
                goto try_rule_1;
            {
                WriteText("tSF_");
                WriteSym(yyP7->DefProc.Parent);
            }
        }
        return;
    try_rule_1:;
    }
    if (Tree_IsType(yyP7, kDefFunc)) {
        {
            if (!((!IsTopLevel(yyP6))))
                goto try_rule_2;
            {
                WriteText("tSF_");
                WriteSym(yyP7->DefFunc.Parent);
            }
        }
        return;
    try_rule_2:;
    }
    {
        WriteText("void");
    }
    return;

    ;
}

static void GenDeclFormals(tTree yyP9, bool yyP8)
{
    if (Tree_IsType(yyP9, kNoFormal)) {
        return;
    }
    if (yyP9->Kind == kAFormal) {
        {
            if (!((IsTimerType(yyP9->AFormal.Type))))
                goto try_rule_2;
            {
                GenDeclFormals(yyP9->AFormal.Next, yyP8);
            }
        }
        return;
    try_rule_2:;

        {
            if (!((IsLocal(yyP9->AFormal.Sym) && yyP8)))
                goto try_rule_3;
            {
                GenDeclFormals(yyP9->AFormal.Next, yyP8);
            }
        }
        return;
    try_rule_3:;

        if (Tree_IsType(yyP9->AFormal.Type, kUserStructTypes)) {
            {
                GenDeclArrayFormal(yyP9->AFormal.Type, yyP9->AFormal.Sym, true);
                GenDeclFormals(yyP9->AFormal.Next, yyP8);
            }
            return;
        }
        if (Tree_IsType(yyP9->AFormal.Type, kArray)) {
            {
                GenDeclArrayFormal(yyP9->AFormal.Type, yyP9->AFormal.Sym, true);
                GenDeclFormals(yyP9->AFormal.Next, yyP8);
            }
            return;
        }
        if (yyP9->AFormal.By->Kind == kByVal) {
            {
                CCodeType(yyP9->AFormal.Type);
                WriteText(" ");
                WriteSym(yyP9->AFormal.Sym);
                WriteText(";");
                NewLine();
                GenDeclFormals(yyP9->AFormal.Next, yyP8);
            }
            return;
        }
        if (yyP9->AFormal.By->Kind == kByRef) {
            {
                CCodeType(yyP9->AFormal.Type);
                WriteText(" *");
                WriteSym(yyP9->AFormal.Sym);
                WriteText(";");
                NewLine();
                GenDeclFormals(yyP9->AFormal.Next, yyP8);
            }
            return;
        }
    }
    PassFailed("GenDeclFormals");
    ;
}

static void GenDeclArrayFormal(tTree yyP12, tSymbol yyP11, bool yyP10)
{
    if (Tree_IsType(yyP12, kArray)) {
        if (yyP12->Array.Expr->Kind == kUnBound) {
            if (yyP10 == true) {
                {
                    GenDeclArrayFormal(yyP12->Array.Type, yyP11, true);
                    WriteText("INT ");
                    WriteSym(yyP11);
                    WriteStr(DIM);
                    WriteInt(TypeDepth(yyP12));
                    WriteText(";");
                    NewLine();
                }
                return;
            }
            {
                GenDeclArrayFormal(yyP12->Array.Type, yyP11, false);
            }
            return;
        }
        {
            GenDeclArrayFormal(yyP12->Array.Type, yyP11, yyP10);
        }
        return;
    }
    {
        if (!((IsChanType(yyP12))))
            goto try_rule_4;
        {
            CCodeType(yyP12);
            WriteText(" **");
            WriteSym(yyP11);
            WriteText(";");
            NewLine();
        }
    }
    return;
try_rule_4:;

    {
        CCodeType(yyP12);
        WriteText(" *");
        WriteSym(yyP11);
        WriteText(";");
        NewLine();
    }
    return;

    ;
}

static void GenDeclProc(tTree P, bool yyP13)
{

    switch (P->Kind) {
    case kAlt: {
        yyP13 = OpenSSpec(yyP13, NeedsSpecs(P->Alt.SpecList));
        GenDeclSpecs(P->Alt.SpecList);
        GenDeclAltTypeOuter(P, yyP13);
        yyP13 = OpenUSpec(yyP13, NeedsSplit(P->Alt.AltList));
        GenDeclList(P->Alt.AltList, yyP13);
        CloseSpec();
        CloseSpec();
    }
        return;

    case kAltRep: {
        yyP13 = OpenSSpec(yyP13, NeedsSpecs(P->AltRep.SpecList));
        GenDeclSpecs(P->AltRep.SpecList);
        GenDeclAltTypeOuter(P, yyP13);
        GenDeclList(P->AltRep.AltList, yyP13);
        CloseSpec();
    }
        return;

    case kCaseIn: {
        yyP13 = OpenSSpec(yyP13, NeedsSpecs(P->CaseIn.SpecList));
        GenDeclSpecs(P->CaseIn.SpecList);
        yyP13 = OpenUSpec(yyP13, NeedsSplit(P->CaseIn.CaseList));
        GenDeclList(P->CaseIn.CaseList, yyP13);
        CloseSpec();
        CloseSpec();
    }
        return;

    case kSeq: {
        yyP13 = OpenSSpec(yyP13, NeedsSpecs(P->Seq.SpecList));
        GenDeclSpecs(P->Seq.SpecList);
        yyP13 = OpenUSpec(yyP13, NeedsSplit(P->Seq.ProcList));
        GenDeclList(P->Seq.ProcList, yyP13);
        CloseSpec();
        CloseSpec();
    }
        return;

    case kSeqRep: {
        yyP13 = OpenSSpec(yyP13, NeedsSpecs(P->SeqRep.SpecList));
        GenDeclSpecs(P->SeqRep.SpecList);
        GenNLRepState(P->SeqRep.Replicator);
        GenDeclProc(P->SeqRep.Process, yyP13);
        CloseSpec();
    }
        return;

    case kPar: {
        yyP13 = OpenSSpec(yyP13, (NeedsSpecs(P->Par.SpecList) || NeedsSplit(P->Par.ProcList)));
        GenDeclSpecs(P->Par.SpecList);
        GenDeclList(P->Par.ProcList, yyP13);
        CloseSpec();
    }
        return;

    case kParRep: {
        yyP13 = OpenSSpec(yyP13, NeedsSpecs(P->ParRep.SpecList));
        GenDeclSpecs(P->ParRep.SpecList);
        GenNLRepState(P->ParRep.Replicator);
        GenDeclProc(P->ParRep.Process, yyP13);
        CloseSpec();
    }
        return;

    case kProcessor: {
        yyP13 = OpenSSpec(yyP13, NeedsSpecs(P->Processor.SpecList));
        GenDeclSpecs(P->Processor.SpecList);
        GenDeclProc(P->Processor.Process, yyP13);
        CloseSpec();
    }
        return;

    case kIf: {
        yyP13 = OpenSSpec(yyP13, NeedsSpecs(P->If.SpecList));
        GenDeclSpecs(P->If.SpecList);
        yyP13 = OpenUSpec(yyP13, NeedsSplit(P->If.ChoiceList));
        GenDeclList(P->If.ChoiceList, yyP13);
        CloseSpec();
        CloseSpec();
    }
        return;

    case kIfRep: {
        yyP13 = OpenSSpec(yyP13, NeedsSpecs(P->IfRep.SpecList));
        GenDeclSpecs(P->IfRep.SpecList);
        GenNLRepState(P->IfRep.Replicator);
        GenDeclList(P->IfRep.ChoiceList, yyP13);
        CloseSpec();
    }
        return;

    case kCase: {
        yyP13 = OpenSSpec(yyP13, NeedsSpecs(P->Case.SpecList));
        GenDeclSpecs(P->Case.SpecList);
        yyP13 = OpenUSpec(yyP13, NeedsSplit(P->Case.ChoiceList));
        GenDeclList(P->Case.ChoiceList, yyP13);
        CloseSpec();
        CloseSpec();
    }
        return;

    case kWhile: {
        yyP13 = OpenSSpec(yyP13, NeedsSpecs(P->While.SpecList));
        GenDeclSpecs(P->While.SpecList);
        GenDeclProc(P->While.Process, yyP13);
        CloseSpec();
    }
        return;

    case kInstance: {
        yyP13 = OpenSSpec(yyP13, P->Instance.SpecList->SpecList.DCL > 1);
        GenDeclSpecs(P->Instance.SpecList);
        CloseSpec();
    }
        return;
    }

    {
        yyP13 = OpenSSpec(yyP13, P->Process.SpecList->SpecList.DCL > 1);
        GenDeclSpecs(P->Process.SpecList);
        CloseSpec();
    }
    return;

    ;
}

static void GenDeclList(tTree T, bool yyP14)
{
    bool S2;

    switch (T->Kind) {
    case kNoProcess:
        return;

    case kAProcess: {
        GenDeclProc(T->AProcess.Process, yyP14);
        GenDeclList(T->AProcess.Next, yyP14);
    }
        return;

    case kNoAlt:
        return;

    case kAnAlt: {
        S2 = OpenSSpec(yyP14, NeedsSpecs(T->AnAlt.SpecList));
        GenDeclSpecs(T->AnAlt.SpecList);
        GenDeclGuard(T->AnAlt.Guard, S2);
        CloseSpec();
        GenDeclList(T->AnAlt.Next, yyP14);
    }
        return;

    case kANewAlt: {
        S2 = OpenSSpec(yyP14, NeedsSpecs(T->ANewAlt.SpecList));
        GenDeclSpecs(T->ANewAlt.SpecList);
        GenDeclProc(T->ANewAlt.AltType, S2);
        CloseSpec();
        GenDeclList(T->ANewAlt.Next, yyP14);
    }
        return;

    case kNoChoice:
        return;

    case kAChoice: {
        S2 = OpenSSpec(yyP14, NeedsSpecs(T->AChoice.SpecList));
        GenDeclSpecs(T->AChoice.SpecList);
        GenDeclProc(T->AChoice.Process, S2);
        CloseSpec();
        GenDeclList(T->AChoice.Next, yyP14);
    }
        return;

    case kANewIf: {
        S2 = OpenSSpec(yyP14, NeedsSpecs(T->ANewIf.SpecList));
        GenDeclSpecs(T->ANewIf.SpecList);
        GenDeclProc(T->ANewIf.IfType, S2);
        CloseSpec();
        GenDeclList(T->ANewIf.Next, yyP14);
    }
        return;

    case kNoCase:
        return;

    case kACase: {
        S2 = OpenSSpec(yyP14, NeedsSpecs(T->ACase.SpecList));
        GenDeclSpecs(T->ACase.SpecList);
        GenDeclProc(T->ACase.Process, S2);
        CloseSpec();
        GenDeclList(T->ACase.Next, yyP14);
    }
        return;
    }

    PassFailed("GenDeclList");
    ;
}

static void GenDeclGuard(tTree yyP16, bool yyP15)
{
    if (yyP16->Kind == kAltInput) {
        {
            yyP15 = OpenSSpec(yyP15, (NeedsSpecs(yyP16->AltInput.Input->Input.SpecList) ||
                                      NeedsSplit(yyP16->AltInput.Process)));
            GenDeclProc(yyP16->AltInput.Input, yyP15);
            GenDeclProc(yyP16->AltInput.Process, yyP15);
            CloseSpec();
        }
        return;
    }
    if (yyP16->Kind == kAltTimer) {
        {
            yyP15 = OpenSSpec(yyP15, (NeedsSpecs(yyP16->AltTimer.After->After.SpecList) ||
                                      NeedsSplit(yyP16->AltTimer.Process)));
            GenDeclProc(yyP16->AltTimer.After, yyP15);
            GenDeclProc(yyP16->AltTimer.Process, yyP15);
            CloseSpec();
        }
        return;
    }
    if (yyP16->Kind == kAltCaseIn) {
        {
            GenDeclProc(yyP16->AltCaseIn.CaseIn, yyP15);
        }
        return;
    }
    if (yyP16->Kind == kNoInput) {
        {
            GenDeclProc(yyP16->NoInput.Process, yyP15);
        }
        return;
    }
    PassFailed("GenDeclGuard");
    ;
}

static void GenDeclAltTypeOuter(tTree yyP18, bool yyP17)
{
    {
        if (!((yyP18->AltType.TLA)))
            goto try_rule_1;
        {
            OpenSSpec(yyP17, (yyP18->AltType.ARC > 0));
            GenDeclAltTypeInner(yyP18);
            CloseSpec();
        }
    }
    return;
try_rule_1:;

    return;

    ;
}

static void GenDeclAltTypeInner(tTree yyP19)
{
    if (yyP19->Kind == kAlt) {
        {
            GenDeclAltList(yyP19->Alt.AltList);
        }
        return;
    }
    if (yyP19->Kind == kAltRep) {
        {
            GenDeclAltRep(yyP19->AltRep.Replicator);
            GenDeclAltList(yyP19->AltRep.AltList);
        }
        return;
    }
    PassFailed("GenDeclAltTypeInner");
    ;
}

static void GenDeclAltList(tTree yyP20)
{
    if (yyP20->Kind == kNoAlt) {
        return;
    }
    if (yyP20->Kind == kAnAlt) {
        {
            GenDeclAltList(yyP20->AnAlt.Next);
        }
        return;
    }
    if (yyP20->Kind == kANewAlt) {
        {
            GenDeclAltTypeInner(yyP20->ANewAlt.AltType);
            GenDeclAltList(yyP20->ANewAlt.Next);
        }
        return;
    }
    PassFailed("GenDeclAltList");
    ;
}

static void GenDeclAltRep(tTree yyP21)
{
    {
        WriteText("INT ");
        WriteSym(yyP21->Replicator.Sym);
        WriteText("_Alt;");
        NewLine();
        GenNLRepState(yyP21);
    }
    return;

    ;
}

static void GenNLRepState(tTree yyP22)
{
    {
        if (!((!IsLocal(yyP22->Replicator.Sym))))
            goto try_rule_1;
        {
            if (!((IsConstInt(yyP22->Replicator.From))))
                goto try_rule_1;
            {
                if (!((IsConstInt(yyP22->Replicator.For))))
                    goto try_rule_1;
                {
                    WriteText("INT ");
                    WriteSym(yyP22->Replicator.Sym);
                    WriteText(";");
                    NewLine();
                    ReplaceSymId(
                        yyP22->Replicator.Sym,
                        PrefixId(CurSpec().PrefixId, Symbol(yyP22->Replicator.Sym).CId, '.'));
                }
            }
        }
    }
    return;
try_rule_1:;

    {
        if (!((!IsLocal(yyP22->Replicator.Sym))))
            goto try_rule_2;
        {
            WriteText("INT ");
            WriteSym(yyP22->Replicator.Sym);
            WriteText(";");
            NewLine();
            WriteText("INT ");
            WriteSym(yyP22->Replicator.Sym);
            WriteText("_End;");
            NewLine();
            ReplaceSymId(yyP22->Replicator.Sym,
                         PrefixId(CurSpec().PrefixId, Symbol(yyP22->Replicator.Sym).CId, '.'));
        }
    }
    return;
try_rule_2:;

    return;

    ;
}

static void GenDeclSpecs(tTree yyP23)
{
    if (yyP23->Kind == kNoSpec) {
        return;
    }
    if (yyP23->Kind == kASpec) {
        {
            GenDeclNLSpec(yyP23->ASpec.Spec);
            GenDeclSpecs(yyP23->ASpec.Next);
        }
        return;
    }
    PassFailed("GenDeclSpecs");
    ;
}

static void GenDeclNLSpec(tTree yyP24)
{

    switch (yyP24->Kind) {
    case kDecl: {
        GenDeclNLIdList(yyP24->Decl.Type, yyP24->Decl.IdList);
    }
        return;

    case kVal: {
        if (!((IsLocal(yyP24->Val.Sym))))
            goto try_rule_2;
    }
        return;
    try_rule_2:;

        break;
    case kValRetypes:
    case kValReshapes: {
        if (!((IsLocal(yyP24->ValRetypes.Sym))))
            goto try_rule_3;
    }
        return;
    try_rule_3:;

        break;
    case kRetypes:
    case kReshapes: {
        if (!((IsLocal(yyP24->Retypes.Sym))))
            goto try_rule_4;
    }
        return;
    try_rule_4:;

        break;
    case kIs: {
        if (!((IsLocal(yyP24->Is.Sym))))
            goto try_rule_5;
    }
        return;
    try_rule_5:;

        break;
    case kCallFrame: {
        if (!((IsAtomicProc(SymbolKind(yyP24->CallFrame.Sym)))))
            goto try_rule_6;
    }
        return;
    try_rule_6:;

        {
            WriteText("tSF_");
            WriteSym(yyP24->CallFrame.Sym);
            WriteText(" ");
            WriteId(yyP24->CallFrame.Id);
            WriteText(";");
            NewLine();
            yyP24->CallFrame.Id = PrefixId(CurSpec().PrefixId, yyP24->CallFrame.Id, '.');
        }
        return;

    case kParFrame: {
        if (!((yyP24->ParFrame.Rep > 0)))
            goto try_rule_8;
        {
            WriteText("tTask ");
            WriteId(yyP24->ParFrame.TId);
            WriteText("[");
            WriteInt(yyP24->ParFrame.Rep);
            WriteText("]");
            WriteText(";");
            NewLine();
            WriteText("tSF_");
            WriteSym(yyP24->ParFrame.Sym);
            WriteText(" ");
            WriteId(yyP24->ParFrame.FId);
            WriteText("[");
            WriteInt(yyP24->ParFrame.Rep);
            WriteText("]");
            WriteText(";");
            NewLine();
            yyP24->ParFrame.TId = PrefixId(CurSpec().PrefixId, yyP24->ParFrame.TId, '.');
            yyP24->ParFrame.FId = PrefixId(CurSpec().PrefixId, yyP24->ParFrame.FId, '.');
        }
    }
        return;
    try_rule_8:;

        {
            WriteText("tTask ");
            WriteId(yyP24->ParFrame.TId);
            WriteText(";");
            NewLine();
            WriteText("tSF_");
            WriteSym(yyP24->ParFrame.Sym);
            WriteText(" ");
            WriteId(yyP24->ParFrame.FId);
            WriteText(";");
            NewLine();
            yyP24->ParFrame.TId = PrefixId(CurSpec().PrefixId, yyP24->ParFrame.TId, '.');
            yyP24->ParFrame.FId = PrefixId(CurSpec().PrefixId, yyP24->ParFrame.FId, '.');
        }
        return;

    case kDefAProc:
    case kDefProc:
    case kInlineDefProc:
    case kPrototypeProc:
        return;

    case kDefAFunc:
    case kDefFunc:
    case kInlineDefFunc:
    case kDefIsFunc:
    case kInlineDefIsFunc:
    case kPrototypeFunc:
        return;

    case kDefAPro:
    case kDefSeqPro:
    case kDefTagPro:
        return;

    case kNullSpec:
        return;
    }

    {
        GenSpecState(yyP24);
    }
    return;

    ;
}

static void GenDeclSym(tTree yyP27, tSymbol yyP26, bool yyP25)
{
    {
        if (!((IsTimerType(yyP27))))
            goto try_rule_1;
    }
    return;
try_rule_1:;

    if (yyP25 == false) {
        {
            if (!((IsChanType(SymbolType(yyP26)))))
                goto try_rule_2;
            {
                CCodeType(SymbolType(yyP26));
                WriteText(" ");
                WriteSym(yyP26);
                WriteText("_CHAN");
                CCodeTypeId(SymbolType(yyP26));
                WriteText(";");
                NewLine();
                CCodeType(SymbolType(yyP26));
                WriteText(" *");
                WriteSym(yyP26);
                CCodeTypeId(SymbolType(yyP26));
                WriteText(";");
                NewLine();
                ReplaceSymId(yyP26, PrefixId(CurSpec().PrefixId, Symbol(yyP26).CId, '.'));
            }
        }
        return;
    try_rule_2:;
    }
    if (yyP25 == false) {
        {
            CCodeType(SymbolType(yyP26));
            WriteText(" ");
            WriteSym(yyP26);
            CCodeTypeId(SymbolType(yyP26));
            WriteText(";");
            NewLine();
            ReplaceSymId(yyP26, PrefixId(CurSpec().PrefixId, Symbol(yyP26).CId, '.'));
        }
        return;
    }
    {
        CCodeType(SymbolType(yyP26));
        WriteText(" *");
        WriteSym(yyP26);
        CCodeTypeId(SymbolType(yyP26));
        WriteText(";");
        NewLine();
        ReplaceSymId(yyP26, PrefixId(CurSpec().PrefixId, Symbol(yyP26).CId, '.'));
    }
    return;

    ;
}

static void GenDeclArraySym(tTree yyP29, tSymbol yyP28)
{
    {
        if (!((IsTimerType(yyP29))))
            goto try_rule_1;
    }
    return;
try_rule_1:;

    if (Tree_IsType(yyP29, kArray)) {
        if (yyP29->Array.Expr->Kind == kUnBound) {
            {
                WriteText("INT ");
                WriteSym(yyP28);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP29));
                WriteText(";");
                NewLine();
                GenDeclArraySym(yyP29->Array.Type, yyP28);
            }
            return;
        }
        {
            if (!((!IsConstExpr(yyP29->Array.Expr))))
                goto try_rule_3;
            {
                WriteText("INT ");
                WriteSym(yyP28);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP29));
                WriteText(";");
                WriteText("/*SMW*/");
                NewLine();
                GenDeclArraySym(yyP29->Array.Type, yyP28);
            }
        }
        return;
    try_rule_3:;

        {
            GenDeclArraySym(yyP29->Array.Type, yyP28);
        }
        return;
    }
    {
        if (!((IsChanType(SymbolType(yyP28)))))
            goto try_rule_5;
        {
            CCodeType(SymbolType(yyP28));
            WriteText(" **");
            WriteSym(yyP28);
            WriteText(";");
            NewLine();
            ReplaceSymId(yyP28, PrefixId(CurSpec().PrefixId, Symbol(yyP28).CId, '.'));
        }
    }
    return;
try_rule_5:;

    {
        CCodeType(SymbolType(yyP28));
        WriteText(" *");
        WriteSym(yyP28);
        WriteText(";");
        NewLine();
        ReplaceSymId(yyP28, PrefixId(CurSpec().PrefixId, Symbol(yyP28).CId, '.'));
    }
    return;

    ;
}

static bool IsZeroSizeType(tTree yyP30)
{
    if (Tree_IsType(yyP30, kArray)) {
        {
            if (!(((IsConstExpr(yyP30->Array.Expr)) && (ValConstInt(yyP30->Array.Expr) == 0))))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;

        return IsZeroSizeType(yyP30->Array.Type);
    }
    return false;
}

static bool NeedsSpecs(tTree yyP31)
{
    return (yyP31->SpecList.DCL > 0);
}

static bool NeedsSplit(tTree yyP32)
{
    if (Tree_IsType(yyP32, kProcess)) {
        return (yyP32->Process.SLC > 1);
    }
    if (Tree_IsType(yyP32, kProcList)) {
        return (yyP32->ProcList.SLC > 1);
    }
    if (Tree_IsType(yyP32, kChoiceList)) {
        return (yyP32->ChoiceList.SLC > 1);
    }
    if (Tree_IsType(yyP32, kAltList)) {
        return (yyP32->AltList.SLC > 1);
    }
    if (Tree_IsType(yyP32, kGuard)) {
        return (yyP32->Guard.SLC > 1);
    }
    if (Tree_IsType(yyP32, kCaseList)) {
        return (yyP32->CaseList.SLC > 1);
    }
    PassFailed("NeedsSplit");
}

static void GenDeclNLIdList(tTree yyP34, tTree yyP33)
{
    if (yyP33->Kind == kAnId) {
        {
            if (!((IsLocal(yyP33->AnId.Sym))))
                goto try_rule_1;
            {
                GenDeclNLIdList(yyP34, yyP33->AnId.Next);
            }
        }
        return;
    try_rule_1:;

        {
            GenDeclSym(yyP34, yyP33->AnId.Sym, false);
            GenDeclNLIdList(yyP34, yyP33->AnId.Next);
        }
        return;
    }
    if (yyP33->Kind == kNoId) {
        return;
    }
    PassFailed("GenDeclNLIdList");
    ;
}

static void GenSpecState(tTree yyP35)
{
    if (yyP35->Kind == kVal) {
        if (Tree_IsType(yyP35->Val.Expr, kStringElement)) {
            {
                if (!((IsConstExpr(yyP35->Val.Expr))))
                    goto try_rule_1;
                {
                    if (!((!IsScalarType(ExprType(yyP35->Val.Expr)))))
                        goto try_rule_1;
                    {
                        GenDeclArraySym(yyP35->Val.Type, yyP35->Val.Sym);
                    }
                }
            }
            return;
        try_rule_1:;

            {
                Message("Unexpected string element", xxError, yyP35->Val.Pos);
            }
            return;
        }
        if (yyP35->Val.Expr->Kind == kElementalExpr) {
            {
                if (!((IsConstExpr(yyP35->Val.Expr))))
                    goto try_rule_2;
                {
                    if (!((!IsScalarType(ExprType(yyP35->Val.Expr)))))
                        goto try_rule_2;
                    {
                        GenDeclArraySym(yyP35->Val.Type, yyP35->Val.Sym);
                    }
                }
            }
            return;
        try_rule_2:;

            if (Tree_IsType(yyP35->Val.Expr->ElementalExpr.Elemental, kTable)) {
                {
                    GenDeclSym(yyP35->Val.Type, yyP35->Val.Sym, false);
                }
                return;
            }
            if (Tree_IsType(yyP35->Val.Expr->ElementalExpr.Elemental, kTableElement)) {
                {
                    Message("Unexpected table element", xxError, yyP35->Val.Pos);
                }
                return;
            }
        }
        if (yyP35->Val.Expr->Kind == kFuncCall) {
            {
                if (!((IsSTVFunction(SymbolKind(yyP35->Val.Expr->FuncCall.Sym)))))
                    goto try_rule_6;
                {
                    GenDeclSym(yyP35->Val.Type, yyP35->Val.Sym, false);
                }
            }
            return;
        try_rule_6:;
        }
        {
            if (!((IsScalarType(SymbolType(yyP35->Val.Sym)))))
                goto try_rule_18;
            {
                if (!((IsConstExpr(yyP35->Val.Expr))))
                    goto try_rule_18;
                {
                    if (!((!IsNewSymbol(yyP35->Val.Sym))))
                        goto try_rule_18;
                }
            }
        }
        return;
    try_rule_18:;

        {
            if (!((IsScalarType(SymbolType(yyP35->Val.Sym)))))
                goto try_rule_19;
            {
                GenDeclSym(SymbolType(yyP35->Val.Sym), yyP35->Val.Sym, false);
            }
        }
        return;
    try_rule_19:;

        {
            GenDeclArraySym(SymbolType(yyP35->Val.Sym), yyP35->Val.Sym);
        }
        return;
    }
    if (Tree_IsType(yyP35, kValRetypes)) {
        if (Tree_IsType(yyP35->ValRetypes.Expr, kStringElement)) {
            {
                if (!((IsConstExpr(yyP35->ValRetypes.Expr))))
                    goto try_rule_3;
                {
                    if (!((!IsScalarType(yyP35->ValRetypes.Type))))
                        goto try_rule_3;
                    {
                        GenDeclArraySym(yyP35->ValRetypes.Type, yyP35->ValRetypes.Sym);
                    }
                }
            }
            return;
        try_rule_3:;

            {
                Message("Unexpected string retypes", xxError, yyP35->ValRetypes.Pos);
            }
            return;
        }
        if (yyP35->ValRetypes.Expr->Kind == kElementalExpr) {
            {
                if (!((IsConstExpr(yyP35->ValRetypes.Expr))))
                    goto try_rule_4;
                {
                    if (!((!IsScalarType(yyP35->ValRetypes.Type))))
                        goto try_rule_4;
                    {
                        if (!((!IS_Mode(xxEmulate))))
                            goto try_rule_4;
                        {
                            GenDeclArraySym(yyP35->ValRetypes.Type, yyP35->ValRetypes.Sym);
                        }
                    }
                }
            }
            return;
        try_rule_4:;

            if (Tree_IsType(yyP35->ValRetypes.Expr->ElementalExpr.Elemental, kTableElement)) {
                {
                    Message("Unexpected table retypes", xxError, yyP35->ValRetypes.Pos);
                }
                return;
            }
        }
        {
            if (!((IsScalarType(yyP35->ValRetypes.Type))))
                goto try_rule_21;
            {
                GenDeclSym(yyP35->ValRetypes.Type, yyP35->ValRetypes.Sym, false);
            }
        }
        return;
    try_rule_21:;

        {
            if (!((IS_Mode(xxEmulate))))
                goto try_rule_22;
            {
                if (!((RetypeSize(yyP35->ValRetypes.Type) !=
                       RetypeSize(ExprType(yyP35->ValRetypes.Expr)))))
                    goto try_rule_22;
                {
                    if (!((IsBoundedType(yyP35->ValRetypes.Type))))
                        goto try_rule_22;
                    {
                        GenDeclSym(yyP35->ValRetypes.Type, yyP35->ValRetypes.Sym, false);
                    }
                }
            }
        }
        return;
    try_rule_22:;

        {
            GenDeclArraySym(yyP35->ValRetypes.Type, yyP35->ValRetypes.Sym);
        }
        return;
    }
    if (yyP35->Kind == kIs) {
        if (Tree_IsType(yyP35->Is.Elemental, kTable)) {
            {
                GenDeclSym(yyP35->Is.Type, yyP35->Is.Sym, false);
            }
            return;
        }
        if (Tree_IsType(yyP35->Is.Elemental, kTableElement)) {
            {
                Message("Unexpected table element", xxError, yyP35->Is.Pos);
            }
            return;
        }
        {
            if (!((IsScalarType(SymbolType(yyP35->Is.Sym)))))
                goto try_rule_13;
            {
                GenDeclSym(SymbolType(yyP35->Is.Sym), yyP35->Is.Sym, false);
            }
        }
        return;
    try_rule_13:;

        {
            GenDeclArraySym(SymbolType(yyP35->Is.Sym), yyP35->Is.Sym);
        }
        return;
    }
    if (Tree_IsType(yyP35, kRetypes)) {
        {
            if (!((IsScalarType(yyP35->Retypes.Type))))
                goto try_rule_15;
            {
                GenDeclSym(yyP35->Retypes.Type, yyP35->Retypes.Sym, false);
            }
        }
        return;
    try_rule_15:;

        {
            if (!((IS_Mode(xxEmulate))))
                goto try_rule_16;
            {
                if (!((!IsChanType(yyP35->Retypes.Type))))
                    goto try_rule_16;
                {
                    if (!((!IsChanType(ElementType(yyP35->Retypes.Elemental)))))
                        goto try_rule_16;
                    {
                        if (!((RetypeSize(yyP35->Retypes.Type) !=
                               RetypeSize(ElementType(yyP35->Retypes.Elemental)))))
                            goto try_rule_16;
                        {
                            if (!((IsBoundedType(yyP35->Retypes.Type))))
                                goto try_rule_16;
                            {
                                GenDeclSym(yyP35->Retypes.Type, yyP35->Retypes.Sym, false);
                            }
                        }
                    }
                }
            }
        }
        return;
    try_rule_16:;

        {
            GenDeclArraySym(yyP35->Retypes.Type, yyP35->Retypes.Sym);
        }
        return;
    }
    if (yyP35->Kind == kDeclType) {
        return;
    }
    {
        WNYI(yyP35, yyP35->Spec.Pos);
    }
    return;

    ;
}

int CountRepDecls(tTree yyP36)
{
    {
        if (!((IsLocal(yyP36->Replicator.Sym))))
            goto try_rule_1;
    }
    return 0;
try_rule_1:;

    {
        if (!((IsConstInt(yyP36->Replicator.From))))
            goto try_rule_2;
        {
            if (!((IsConstInt(yyP36->Replicator.For))))
                goto try_rule_2;
        }
    }
    return 1;
try_rule_2:;

    return 2;
}

int CountAltRepDecls(tTree yyP37)
{
    return CountRepDecls(yyP37) + 1;
}

static int CountAbbrev(tTree yyP38)
{
    if (Tree_IsType(yyP38, kArray)) {
        if (yyP38->Array.Expr->Kind == kUnBound) {
            return 1 + CountAbbrev(yyP38->Array.Type);
        }
        {
            if (!((!IsConstExpr(yyP38->Array.Expr))))
                goto try_rule_2;
        }
        return 1 + CountAbbrev(yyP38->Array.Type);
    try_rule_2:;

        return CountAbbrev(yyP38->Array.Type);
    }
    return 1;
}

static int CountIdList(tTree yyP39)
{
    if (yyP39->Kind == kNoId) {
        return 0;
    }
    if (yyP39->Kind == kAnId) {
        return (IsNonLocal(yyP39->AnId.Sym) ? CountIdList(yyP39->AnId.Next) + 1
                                            : CountIdList(yyP39->AnId.Next));
    }
    PassFailed("CountIdList");
}

static int CountDecl(tTree yyP40)
{
    {
        if (!((IsTimerType(yyP40->Decl.Type))))
            goto try_rule_1;
    }
    return 0;
try_rule_1:;

    {
        if (!((IsChanType(yyP40->Decl.Type))))
            goto try_rule_2;
    }
    return 2 * CountIdList(yyP40->Decl.IdList);
try_rule_2:;

    return CountIdList(yyP40->Decl.IdList);
}

int CountSpec(tTree yyP41)
{

    switch (yyP41->Kind) {
    case kDefAProc:
    case kDefProc:
    case kInlineDefProc:
    case kPrototypeProc:
        return 0;

    case kDefAFunc:
    case kDefFunc:
    case kInlineDefFunc:
    case kDefIsFunc:
    case kInlineDefIsFunc:
    case kPrototypeFunc:
        return 0;

    case kParFrame:
        return 2;

    case kCallFrame:
        return 1;

    case kDecl:
        return CountDecl(yyP41);

    case kVal: {
        if (!((IsScalarType(SymbolType(yyP41->Val.Sym)))))
            goto try_rule_6;
        {
            if (!((IsConstExpr(yyP41->Val.Expr))))
                goto try_rule_6;
            {
                if (!((!IsNewSymbol(yyP41->Val.Sym))))
                    goto try_rule_6;
            }
        }
    }
        return 0;
    try_rule_6:;

        return IsNonLocal(yyP41->Val.Sym) ? CountAbbrev(SymbolType(yyP41->Val.Sym)) : 0;

    case kIs:
        return IsNonLocal(yyP41->Is.Sym) ? CountAbbrev(SymbolType(yyP41->Is.Sym)) : 0;

    case kRetypes:
    case kReshapes:
        return IsNonLocal(yyP41->Retypes.Sym) ? CountAbbrev(SymbolType(yyP41->Retypes.Sym)) : 0;

    case kValRetypes:
    case kValReshapes:
        return IsNonLocal(yyP41->ValRetypes.Sym) ? CountAbbrev(SymbolType(yyP41->ValRetypes.Sym))
                                                 : 0;
    }

    return 1;
}

tTree GenCode(tTree T)
{

    switch (T->Kind) {
    case kStart:
        return NoTree;

    case kDefFunc:
    case kInlineDefFunc: {
        SetPosition(T->DefFunc.Pos);
        CurProc = T;
        InitBlocks();
        GenFuncHead(T);
        NewLine();
        GenFuncEntry(T);
        BeginAtomicBlock(T->DefFunc.Valof->Valof.SpecList, NoTree, false);
        GenProcess(T->DefFunc.Valof->Valof.Process);
        GenFuncExit(T);
        EndAtomicBlock(T->DefFunc.Valof->Valof.SpecList);
        GenFuncTail(T);
    }
        return T->DefFunc.CGNext;

    case kDefProc:
    case kInlineDefProc: {
        SetPosition(T->DefProc.Pos);
        CurProc = T;
        InitBlocks();
        GenProcHead(T);
        NewLine();
        GenProcEntry(T);
        GenProcess(T->DefProc.Process);
        GenProcTail(T);
    }
        return T->DefProc.CGNext;

    case kDefIsFunc:
    case kInlineDefIsFunc: {
        WNYI(T, T->DefIsFunc.Pos);
    }
        return T->DefIsFunc.CGNext;

    case kDefAFunc:
    case kPrototypeFunc:
        return T->DefAFunc.CGNext;

    case kDefAProc:
    case kPrototypeProc:
        return T->DefAProc.CGNext;

    case kHCode: {
        WriteCCode(T->HCode.Code, T->HCode.Pos, T->HCode.Scope);
        NewLine();
    }
        return T->HCode.CGNext;
    }

    PassFailed("GenCode");
}

static void GenProcHead(tTree DP)
{
    bool comma = false;
    {
        CONDWrite(!IsTopLevel(DP->DefProc.Sym), "static ");
        WriteText("void ");
        CONDWrite(IsInlined(DP), "inline ");
        WriteSym(DP->DefProc.Sym);
        WriteText(" (");
        if (!((false)))
            goto try_rule_1;
    }
    return;
try_rule_1:;

    {
        if (!((!IsAtomicProc(DP) || IsParProc(DP))))
            goto try_rule_2;
        {
            WriteText("tSF_");
            WriteSym(DP->DefProc.Sym);
            WriteText(" *FP)");
        }
    }
    return;
try_rule_2:;

    {
        if (!((NeedsChain(DP))))
            goto try_rule_3;
        {
            WriteText("tSF_");
            WriteSym(DP->DefProc.Parent);
            WriteText(" *PP");
            comma = true;
            if (!((false)))
                goto try_rule_3;
        }
    }
    return;
try_rule_3:;

    {
        comma = GenFormals(DP->DefProc.Formals, comma);
        CONDWrite(!comma, "void");
        WriteText(")");
    }
    return;

    ;
}

static void GenProcEntry(tTree DP)
{
    {
        if (!((!IsAtomicProc(DP))))
            goto try_rule_1;
        {
            WriteText("{");
            NewLine();
            Indent();
            WriteText("while(true)");
            NewLine();
            WriteText("{");
            NewLine();
            Indent();
            WriteText("switch(FP->_Header.IP)");
            NewLine();
            WriteText("{");
            NewLine();
            Indent();
            CurrentLabel = -1;
            Indent();
            GenLabel();
            GenSetListScope(DP->DefProc.Formals);
        }
    }
    return;
try_rule_1:;

    {
        if (!((IsParProc(DP))))
            goto try_rule_2;
        {
            WriteText("{");
            NewLine();
            Indent();
            GenSetListScope(DP->DefProc.Formals);
        }
    }
    return;
try_rule_2:;

    {
        WriteText("{");
        Indent();
        NewLine();
        WriteText("tSF_");
        WriteSym(DP->DefProc.Sym);
        WriteText(" SF;");
        NewLine();
        WriteText("tSF_");
        WriteSym(DP->DefProc.Sym);
        WriteText(" *FP = &SF;");
        NewLine();
        GenSetListScope(DP->DefProc.Formals);
        GenNLFormals(DP->DefProc.Formals);
        if (!((NeedsChain(DP))))
            goto try_rule_3;
        {
            WriteText("FP->Chain = PP;");
            NewLine();
        }
    }
    return;
try_rule_3:;

    return;

    ;
}

static void GenProcTail(tTree DP)
{
    {
        if (!((DP->DefProc.isPar)))
            goto try_rule_1;
        {
            WriteText("ENDP();");
            if (!((false)))
                goto try_rule_1;
        }
    }
    return;
try_rule_1:;

    {
        if (!((IsAtomicProc(DP))))
            goto try_rule_2;
        {
            Outdent();
            WriteText("}");
            NewLine();
            BlankLine();
        }
    }
    return;
try_rule_2:;

    {
        if (!((!DP->DefProc.isPar)))
            goto try_rule_3;
        {
            WriteText("RETURN();");
            if (!((false)))
                goto try_rule_3;
        }
    }
    return;
try_rule_3:;

    {
        Outdent();
        WriteText("default: SETERR(MSG_IP);");
        NewLine();
        Outdent();
        WriteText("}");
        NewLine();
        Outdent();
        WriteText("}");
        NewLine();
        Outdent();
        WriteText("}");
        NewLine();
        BlankLine();
    }
    return;

    ;
}

static void GenFuncHead(tTree DF)
{
    bool comma = false;
    if (DF->DefFunc.TypeList->Kind == kAType) {
        {
            if (!((!IsMVFunction(DF) && !IsSTVFunction(DF))))
                goto try_rule_1;
            {
                CONDWrite((IsInlined(DF)) || !IsTopLevel(DF->DefFunc.Sym), "static ");
                CCodeType(DF->DefFunc.TypeList->AType.Type);
                WriteText(" ");
                CONDWrite(IsInlined(DF), "inline ");
                WriteSym(DF->DefFunc.Sym);
                WriteText("(");
                if (!((false)))
                    goto try_rule_1;
            }
        }
        return;
    try_rule_1:;
    }
    {
        if (!((IsMVFunction(DF) || IsSTVFunction(DF))))
            goto try_rule_2;
        {
            CONDWrite(!IsTopLevel(DF->DefFunc.Sym), "static ");
            WriteText("void ");
            CONDWrite(IsInlined(DF), "inline ");
            WriteSym(DF->DefFunc.Sym);
            WriteText("(");
            if (!((false)))
                goto try_rule_2;
        }
    }
    return;
try_rule_2:;

    {
        if (!((NeedsChain(DF))))
            goto try_rule_3;
        {
            WriteText("tSF_");
            WriteSym(DF->DefFunc.Parent);
            WriteText(" *PP");
            comma = true;
            if (!((false)))
                goto try_rule_3;
        }
    }
    return;
try_rule_3:;

    {
        comma = GenFormals(DF->DefFunc.Formals, comma);
        if (!((false)))
            goto try_rule_4;
    }
    return;
try_rule_4:;

    {
        if (!((IsMVFunction(DF) || IsSTVFunction(DF))))
            goto try_rule_5;
        {
            GenMVFormals(DF->DefFunc.TypeList, 0, comma);
            WriteText(")");
        }
    }
    return;
try_rule_5:;

    {
        CONDWrite(!comma, "void ");
        WriteText(")");
    }
    return;

    ;
}

static void GenFuncEntry(tTree DF)
{
    {
        WriteText("{");
        Indent();
        NewLine();
        if (!((!IsMVFunction(DF) && !IsSTVFunction(DF))))
            goto try_rule_1;
        {
            CCodeType(DF->DefFunc.TypeList->AType.Type);
            WriteText(" _Result;");
            NewLine();
            if (!((false)))
                goto try_rule_1;
        }
    }
    return;
try_rule_1:;

    {
        WriteText("tSF_");
        WriteSym(DF->DefFunc.Sym);
        WriteText(" SF;");
        NewLine();
        WriteText("tSF_");
        WriteSym(DF->DefFunc.Sym);
        WriteText(" *FP = &SF;");
        NewLine();
        GenSetListScope(DF->DefFunc.Formals);
        GenNLFormals(DF->DefFunc.Formals);
        if (!((NeedsChain(DF))))
            goto try_rule_2;
        {
            WriteText("FP->Chain = PP;");
            NewLine();
        }
    }
    return;
try_rule_2:;

    return;

    ;
}

static void GenFuncExit(tTree DF)
{
    {
        if (!((IsMVFunction(DF) || IsSTVFunction(DF))))
            goto try_rule_1;
        {
            GenMVFResult(DF->DefFunc.Valof->Valof.ExprList, 0);
        }
    }
    return;
try_rule_1:;

    if (DF->DefFunc.Valof->Valof.ExprList->Kind == kAnExpr) {
        if (DF->DefFunc.Valof->Valof.ExprList->AnExpr.Next->Kind == kNoExpr) {
            {
                WriteText("_Result = ");
                CodeExpr(DF->DefFunc.Valof->Valof.ExprList->AnExpr.Expr);
                WriteText(";");
                NewLine();
            }
            return;
        }
    }
    PassFailed("GenFuncExit");
    ;
}

static void GenFuncTail(tTree DF)
{
    {
        if (!((!IsMVFunction(DF) && !IsSTVFunction(DF))))
            goto try_rule_1;
        {
            WriteText("return _Result;");
            NewLine();
            if (!((false)))
                goto try_rule_1;
        }
    }
    return;
try_rule_1:;

    {
        Outdent();
        WriteText("}");
        NewLine();
        BlankLine();
    }
    return;

    ;
}

static bool GenFormals(tTree yyP43, bool yyP42)
{
    bool comma;
    if (Tree_IsType(yyP43, kNoFormal)) {
        return yyP42;
    }
    if (yyP43->Kind == kAFormal) {
        {
            if (!((IsTimerType(yyP43->AFormal.Type))))
                goto try_rule_2;
            {
                comma = GenFormals(yyP43->AFormal.Next, false);
            }
        }
        return comma;
    try_rule_2:;

        if (Tree_IsType(yyP43->AFormal.Type, kUserStructTypes)) {
            {
                GenArrayFormal(yyP43->AFormal.Type, yyP43->AFormal.Sym, yyP42);
                if (!(GenFormals(yyP43->AFormal.Next, true)))
                    goto try_rule_3;
            }
            return true;
        try_rule_3:;
        }
        if (Tree_IsType(yyP43->AFormal.Type, kArray)) {
            {
                GenArrayFormal(yyP43->AFormal.Type, yyP43->AFormal.Sym, yyP42);
                if (!(GenFormals(yyP43->AFormal.Next, true)))
                    goto try_rule_4;
            }
            return true;
        try_rule_4:;
        }
        if (yyP43->AFormal.By->Kind == kByVal) {
            {
                GenComma(yyP42);
                CCodeType(yyP43->AFormal.Type);
                WriteText(" ");
                WriteSym(yyP43->AFormal.Sym);
                if (!(GenFormals(yyP43->AFormal.Next, true)))
                    goto try_rule_5;
            }
            return true;
        try_rule_5:;
        }
        if (yyP43->AFormal.By->Kind == kByRef) {
            {
                GenComma(yyP42);
                CCodeType(yyP43->AFormal.Type);
                WriteText(" *");
                WriteSym(yyP43->AFormal.Sym);
                if (!(GenFormals(yyP43->AFormal.Next, true)))
                    goto try_rule_6;
            }
            return true;
        try_rule_6:;
        }
    }
    PassFailed("GenFormals");
}

static void GenArrayFormal(tTree yyP46, tSymbol yyP45, bool yyP44)
{
    if (Tree_IsType(yyP46, kArray)) {
        {
            if (!((!IsConstExpr(yyP46->Array.Expr))))
                goto try_rule_1;
            {
                GenComma(yyP44);
                WriteText("INT ");
                WriteSym(yyP45);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP46));
                GenArrayFormal(yyP46->Array.Type, yyP45, true);
            }
        }
        return;
    try_rule_1:;

        {
            GenArrayFormal(yyP46->Array.Type, yyP45, yyP44);
        }
        return;
    }
    {
        if (!((IsChanType(yyP46))))
            goto try_rule_3;
        {
            GenComma(yyP44);
            CCodeType(yyP46);
            WriteText(" **");
            WriteSym(yyP45);
        }
    }
    return;
try_rule_3:;

    {
        GenComma(yyP44);
        CCodeType(yyP46);
        WriteText(" *");
        WriteSym(yyP45);
    }
    return;

    ;
}

static void GenNLFormals(tTree yyP47)
{
    if (yyP47->Kind == kAFormal) {
        {
            if (!((IsTimerType(yyP47->AFormal.Type))))
                goto try_rule_1;
            {
                GenNLFormals(yyP47->AFormal.Next);
            }
        }
        return;
    try_rule_1:;

        if (Tree_IsType(yyP47->AFormal.Type, kArray)) {
            {
                if (!((IsNonLocal(yyP47->AFormal.Sym))))
                    goto try_rule_2;
                {
                    GenNLArrayFormal(yyP47->AFormal.Type, yyP47->AFormal.Sym);
                    GenNLFormals(yyP47->AFormal.Next);
                }
            }
            return;
        try_rule_2:;
        }
        {
            if (!((IsNonLocal(yyP47->AFormal.Sym))))
                goto try_rule_3;
            {
                CodeSym(yyP47->AFormal.Sym);
                WriteText("=");
                WriteSym(yyP47->AFormal.Sym);
                WriteText(";");
                NewLine();
                GenNLFormals(yyP47->AFormal.Next);
            }
        }
        return;
    try_rule_3:;

        {
            GenNLFormals(yyP47->AFormal.Next);
        }
        return;
    }
    if (Tree_IsType(yyP47, kNoFormal)) {
        return;
    }
    PassFailed("GenNLFormals");
    ;
}

static void GenNLArrayFormal(tTree yyP49, tSymbol yyP48)
{
    if (Tree_IsType(yyP49, kArray)) {
        if (yyP49->Array.Expr->Kind == kUnBound) {
            {
                CodeSym(yyP48);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP49));
                WriteText("=");
                WriteSym(yyP48);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP49));
                WriteText(";");
                NewLine();
                GenNLArrayFormal(yyP49->Array.Type, yyP48);
            }
            return;
        }
        {
            GenNLArrayFormal(yyP49->Array.Type, yyP48);
        }
        return;
    }
    {
        CodeSym(yyP48);
        WriteText("=");
        WriteSym(yyP48);
        WriteText(";");
        NewLine();
    }
    return;

    ;
}

static bool AnyNLFormals(tTree yyP50)
{
    if (yyP50->Kind == kAFormal) {
        {
            if (!((IsNonLocal(yyP50->AFormal.Sym))))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;

        {
            if (!((AnyNLFormals(yyP50->AFormal.Next))))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;
    }
    return false;
}

static void GenMVFormals(tTree yyP53, int yyP52, bool yyP51)
{
    if (yyP53->Kind == kNoType) {
        return;
    }
    if (yyP53->Kind == kAType) {
        if (yyP51 == true) {
            {
                WriteText(",");
                if (!((false)))
                    goto try_rule_2;
            }
            return;
        try_rule_2:;
        }
        {
            CCodeType(yyP53->AType.Type);
            WriteText(" *");
            WriteStr(PRM);
            WriteInt(yyP52);
            GenMVFormals(yyP53->AType.Next, yyP52 + 1, true);
        }
        return;
    }
    PassFailed("GenMVFormals");
    ;
}

static void GenMVFResult(tTree yyP55, int yyP54)
{
    if (yyP55->Kind == kNoExpr) {
        return;
    }
    if (yyP55->Kind == kAnExpr) {
        {
            if (!((!IsScalarType(ExprType(yyP55->AnExpr.Expr)))))
                goto try_rule_2;
            {
                WriteText("ASSIGN(");
                WriteStr(PRM);
                WriteInt(yyP54);
                WriteText(",");
                CodeExpr(yyP55->AnExpr.Expr);
                WriteText(",");
                WriteInt(CalcTypeSize(ExprType(yyP55->AnExpr.Expr)));
                WriteText(");");
                NewLine();
                GenMVFResult(yyP55->AnExpr.Next, yyP54 + 1);
            }
        }
        return;
    try_rule_2:;

        {
            WriteText("*");
            WriteStr(PRM);
            WriteInt(yyP54);
            WriteText("=");
            CodeExpr(yyP55->AnExpr.Expr);
            WriteText(";");
            NewLine();
            GenMVFResult(yyP55->AnExpr.Next, yyP54 + 1);
        }
        return;
    }
    PassFailed("GenMVFResult");
    ;
}

static bool NeedsChain(tTree yyP56)
{
    if (Tree_IsType(yyP56, kDefProc)) {
        {
            if (!((UsesFreeVars(yyP56))))
                goto try_rule_1;
            {
                if (!((!IsTopLevel(yyP56->DefProc.Sym))))
                    goto try_rule_1;
            }
        }
        return true;
    try_rule_1:;
    }
    if (Tree_IsType(yyP56, kDefFunc)) {
        {
            if (!((UsesFreeVars(yyP56))))
                goto try_rule_2;
            {
                if (!((!IsTopLevel(yyP56->DefFunc.Sym))))
                    goto try_rule_2;
            }
        }
        return true;
    try_rule_2:;
    }
    return false;
}

static bool UsesFreeVars(tTree yyP57)
{
    {
        if (!((IS_Mode(xxNoUsageChecking))))
            goto try_rule_1;
    }
    return true;
try_rule_1:;

    if (Tree_IsType(yyP57, kDefProc)) {
        {
            if (!((HasReadUsage(yyP57->DefProc.Process->Process.PUOut) ||
                   HasWriteUsage(yyP57->DefProc.Process->Process.PUOut))))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;
    }
    if (Tree_IsType(yyP57, kDefFunc)) {
        {
            if (!((HasReadUsage(yyP57->DefFunc.Valof->Valof.ExprList->ExprList.PUOut) ||
                   HasWriteUsage(yyP57->DefFunc.Valof->Valof.ExprList->ExprList.PUOut))))
                goto try_rule_3;
        }
        return true;
    try_rule_3:;
    }
    if (Tree_IsType(yyP57, kDefIsFunc)) {
        {
            if (!((HasReadUsage(yyP57->DefIsFunc.ExprList->ExprList.PUOut) ||
                   HasWriteUsage(yyP57->DefIsFunc.ExprList->ExprList.PUOut))))
                goto try_rule_4;
        }
        return true;
    try_rule_4:;
    }
    if (yyP57->Kind == kPar) {
        {
            if (!((HasReadUsage(yyP57->Par.ProcList->ProcList.PUOut) ||
                   HasWriteUsage(yyP57->Par.ProcList->ProcList.PUOut))))
                goto try_rule_5;
        }
        return true;
    try_rule_5:;
    }
    if (yyP57->Kind == kParRep) {
        {
            if (!((HasReadUsage(yyP57->ParRep.Process->Process.PUOut) ||
                   HasWriteUsage(yyP57->ParRep.Process->Process.PUOut))))
                goto try_rule_6;
        }
        return true;
    try_rule_6:;
    }
    return false;
}

static bool HasReadUsage(tParUsage yyP58)
{
    if (yyP58 == NULL) {
        {
            return false;
        }
    }
    {
        if (!((!IsEmpty(&yyP58->R))))
            goto try_rule_2;
    }
    return true;
try_rule_2:;

    {
        if (!((Tree_IsType(yyP58->RAL, kAnAccess))))
            goto try_rule_3;
    }
    return true;
try_rule_3:;

    return false;
}

static bool HasWriteUsage(tParUsage yyP59)
{
    if (yyP59 == NULL) {
        {
            return false;
        }
    }
    {
        if (!((!IsEmpty(&yyP59->W))))
            goto try_rule_2;
    }
    return true;
try_rule_2:;

    {
        if (!((Tree_IsType(yyP59->WAL, kAnAccess))))
            goto try_rule_3;
    }
    return true;
try_rule_3:;

    return false;
}

static void GenProcess(tTree yyP60)
{
    int le, ls, lab, endlab;

    switch (yyP60->Kind) {
    case kAssign: {
        BeginAtomicBlock(yyP60->Assign.SpecList, NoTree, false);
        SetPosition(yyP60->Assign.Pos);
        CodeAssign(yyP60->Assign.Lval, yyP60->Assign.Rval);
        EndAtomicBlock(yyP60->Assign.SpecList);
        NewLine();
    }
        return;

    case kCCode: {
        BeginAtomicBlock(yyP60->CCode.SpecList, NoTree, false);
        SetPosition(yyP60->CCode.Pos);
        WriteCCode(yyP60->CCode.Code, yyP60->CCode.Pos, yyP60->CCode.Scope);
        EndAtomicBlock(yyP60->CCode.SpecList);
        NewLine();
    }
        return;

    case kInstance: {
        BeginAtomicBlock(yyP60->Instance.SpecList, NoTree, false);
        SetPosition(yyP60->Instance.Pos);
        GenInstance(SymbolKind(yyP60->Instance.Sym), yyP60->Instance.ExprList,
                    yyP60->Instance.Frame->CallFrame.Id);
        EndAtomicBlock(yyP60->Instance.SpecList);
    }
        return;

    case kWhile: {
        if (!((IsAtomicProcess(yyP60))))
            goto try_rule_4;
        {
            BeginAtomicBlock(yyP60->While.SpecList, NoTree, false);
            SetPosition(yyP60->While.Pos);
            WriteText("while (");
            CodeExpr(yyP60->While.Expr);
            WriteText(")");
            NewLine();
            WriteText("{");
            Indent();
            GenProcess(yyP60->While.Process);
            SetPosition(yyP60->While.Pos);
            Outdent();
            WriteText("}");
            EndAtomicBlock(yyP60->While.SpecList);
            NewLine();
        }
    }
        return;
    try_rule_4:;

        {
            le = NewLabel();
            ls = NewLabel();
            BeginBlock(yyP60->While.SpecList);
            SetPosition(yyP60->While.Pos);
            WriteText("GOTO(");
            WriteLabelValue(le);
            WriteText(");");
            NewLine();
            WriteLabel(ls);
            GenProcess(yyP60->While.Process);
            SetPosition(yyP60->While.Pos);
            WriteLabel(le);
            WriteText("if (");
            CodeExpr(yyP60->While.Expr);
            WriteText(")");
            NewLine();
            WriteText("{");
            Indent();
            WriteText("GOTO(");
            WriteLabelValue(ls);
            WriteText(");");
            Outdent();
            WriteText("}");
            NewLine();
            EndBlock(yyP60->While.SpecList);
        }
        return;

    case kCase: {
        if (!((IsAtomicProcess(yyP60))))
            goto try_rule_6;
        {
            BeginAtomicBlock(yyP60->Case.SpecList, NoTree, false);
            SetPosition(yyP60->Case.Pos);
            WriteText("switch(");
            CodeExpr(yyP60->Case.Selector);
            WriteText(")");
            NewLine();
            WriteText("{");
            Indent();
            GenCaseAtomic(yyP60->Case.ChoiceList, false);
            Outdent();
            WriteText("}");
            NewLine();
            EndAtomicBlock(yyP60->Case.SpecList);
        }
    }
        return;
    try_rule_6:;

        {
            lab = NewLabel();
            BeginBlock(yyP60->Case.SpecList);
            SetPosition(yyP60->Case.Pos);
            WriteText("switch(");
            CodeExpr(yyP60->Case.Selector);
            WriteText(")");
            NewLine();
            WriteText("{");
            NewLine();
            Indent();
            GenCaseSwitches(yyP60->Case.ChoiceList, false);
            Outdent();
            WriteText("}");
            NewLine();
            WriteText("break;");
            NewLine();
            GenCaseCode(yyP60->Case.ChoiceList, lab);
            WriteLabel(lab);
            EndBlock(yyP60->Case.SpecList);
        }
        return;

    case kIfType:
    case kIf:
    case kIfRep: {
        if (!((IsAtomicProcess(yyP60))))
            goto try_rule_8;
        {
            BackIfType(yyP60) = NULL;
            GenIfTypeAtomic(yyP60, false);
        }
    }
        return;
    try_rule_8:;

        {
            lab = NewLabel();
            GenIfType(yyP60, lab);
            WriteText("SETERR(MSG_IF);");
            NewLine();
            WriteLabel(lab);
        }
        return;

    case kSkip: {
        BeginAtomicBlock(yyP60->Skip.SpecList, NoTree, false);
        SetPosition(yyP60->Skip.Pos);
        EndAtomicBlock(yyP60->Skip.SpecList);
    }
        return;

    case kStop: {
        BeginAtomicBlock(yyP60->Stop.SpecList, NoTree, false);
        SetPosition(yyP60->Stop.Pos);
        WriteText("SETERR(MSG_STOP);");
        NewLine();
        EndAtomicBlock(yyP60->Stop.SpecList);
    }
        return;

    case kSeq: {
        if (!((IsAtomicProcess(yyP60))))
            goto try_rule_12;
        {
            BeginAtomicBlock(yyP60->Seq.SpecList, NoTree, false);
            SetPosition(yyP60->Seq.Pos);
            WriteText("{");
            Indent();
            NewLine();
            GenProcList(yyP60->Seq.ProcList);
            Outdent();
            WriteText("}");
            NewLine();
            EndAtomicBlock(yyP60->Seq.SpecList);
        }
    }
        return;
    try_rule_12:;

        {
            BeginBlock(yyP60->Seq.SpecList);
            SetPosition(yyP60->Seq.Pos);
            GenProcList(yyP60->Seq.ProcList);
            EndBlock(yyP60->Seq.SpecList);
        }
        return;

    case kSeqRep: {
        if (!((IsConstExpr(yyP60->SeqRep.Replicator->Replicator.For))))
            goto try_rule_14;
        {
            if (!((ValConstInt(yyP60->SeqRep.Replicator->Replicator.For) == 0)))
                goto try_rule_14;
        }
    }
        return;
    try_rule_14:;

        {
            if (!((IsAtomicProcess(yyP60))))
                goto try_rule_15;
            {
                BeginAtomicBlock(yyP60->SeqRep.SpecList, yyP60->SeqRep.Replicator, false);
                SetPosition(yyP60->SeqRep.Pos);
                GenForLoop(yyP60->SeqRep.Replicator);
                WriteText("{");
                Indent();
                NewLine();
                GenProcess(yyP60->SeqRep.Process);
                Outdent();
                WriteText("}");
                NewLine();
                SetPosition(yyP60->SeqRep.Pos);
                EndAtomicBlock(yyP60->SeqRep.SpecList);
            }
        }
        return;
    try_rule_15:;

        {
            BeginBlock(yyP60->SeqRep.SpecList);
            SetPosition(yyP60->SeqRep.Pos);
            le = GenRepStart(yyP60->SeqRep.Replicator);
            ls = NewLabel();
            WriteLabel(ls);
            GenProcess(yyP60->SeqRep.Process);
            SetPosition(yyP60->SeqRep.Pos);
            GenRepEnd(yyP60->SeqRep.Replicator, ls, le);
            EndBlock(yyP60->SeqRep.SpecList);
        }
        return;

    case kInput: {
        if (!((IsTimerType(ElementType(yyP60->Input.Element)))))
            goto try_rule_17;
        {
            BeginAtomicBlock(yyP60->Input.SpecList, NoTree, false);
            SetPosition(yyP60->Input.Pos);
            GenTimerInput(yyP60->Input.ExprList);
            EndAtomicBlock(yyP60->Input.SpecList);
        }
    }
        return;
    try_rule_17:;

        {
            BeginBlock(yyP60->Input.SpecList);
            SetPosition(yyP60->Input.Pos);
            GenInput(yyP60->Input.Element, ElementType(yyP60->Input.Element),
                     yyP60->Input.ExprList);
            EndBlock(yyP60->Input.SpecList);
        }
        return;

    case kAfter: {
        BeginBlock(yyP60->After.SpecList);
        SetPosition(yyP60->After.Pos);
        lab = NewLabel();
        WriteText("DELAY(");
        CodeExpr(yyP60->After.Expr);
        WriteText(",");
        WriteLabelValue(lab);
        WriteText(");");
        NewLine();
        WriteLabel(lab);
        EndBlock(yyP60->After.SpecList);
    }
        return;

    case kOutput: {
        BeginBlock(yyP60->Output.SpecList);
        SetPosition(yyP60->Output.Pos);
        GenOutput(yyP60->Output.Element, ElementType(yyP60->Output.Element)->Chan.Protocol,
                  yyP60->Output.ExprList);
        EndBlock(yyP60->Output.SpecList);
    }
        return;

    case kAltType:
    case kAlt:
    case kAltRep: {
        tTree yyV1;
        {
            BeginBlock(yyP60->AltType.SpecList);
            SetPosition(yyP60->AltType.Pos);
            WriteText("ALT();");
            NewLine();
            GenEnableAltType(yyP60);
            lab = NewLabel();
            WriteText("ALTWT(");
            WriteLabelValue(lab);
            WriteText(");");
            NewLine();
            WriteLabel(lab);
            WriteText("{");
            Indent();
            NewLine();
            WriteText("BOOL TMP = false;");
            NewLine();
            GenDisableAltType(yyP60);
            GenAssignRepsAltType(yyP60);
            Outdent();
            WriteText("}");
            NewLine();
            WriteText("ALTEND();");
            endlab = NewLabel();
            yyV1 = MakeTree(kNoSpec);
            GenCodeAltType(yyP60, endlab, yyV1);
            WriteLabel(endlab);
            EndBlock(yyP60->AltType.SpecList);
        }
        return;
    }

    case kCaseIn: {
        le = NewLabel();
        BeginBlock(yyP60->CaseIn.SpecList);
        SetPosition(yyP60->CaseIn.Pos);
        WriteText("INPUT1(");
        CodeChannelElement(yyP60->CaseIn.Element, false);
        WriteText(",&FP->_Header.Temp.VBYTE,");
        WriteLabelValue(le);
        WriteText(");");
        NewLine();
        WriteLabel(le);
        le = NewLabel();
        WriteText("switch(FP->_Header.Temp.VBYTE)");
        NewLine();
        WriteText("{");
        NewLine();
        Indent();
        GenCaseInSwitches(yyP60->CaseIn.CaseList);
        Outdent();
        WriteText("}");
        NewLine();
        WriteText("break;");
        NewLine();
        GenCaseInCode(yyP60->CaseIn.CaseList, yyP60->CaseIn.Element, le);
        WriteLabel(le);
        EndBlock(yyP60->CaseIn.SpecList);
    }
        return;

    case kPar:
        if (yyP60->Par.ProcList->Kind == kNoProcess) {
            {
                BeginBlock(yyP60->Par.SpecList);
                SetPosition(yyP60->Par.Pos);
                EndBlock(yyP60->Par.SpecList);
            }
            return;
        }
        {
            if (!((yyP60->Par.PType == xxPlacedPar)))
                goto try_rule_24;
            {
                if (!((UsesFreeVars(yyP60))))
                    goto try_rule_24;
                {
                    if (!((IS_Mode(xxNoFreeVars))))
                        goto try_rule_24;
                    {
                        Message("PLACED PAR uses free variables", xxError, yyP60->Par.Pos);
                    }
                }
            }
        }
        return;
    try_rule_24:;

        {
            if (!((yyP60->Par.PType == xxPlacedPar)))
                goto try_rule_25;
            {
                lab = NewLabel();
                BeginBlock(yyP60->Par.SpecList);
                SetPosition(yyP60->Par.Pos);
                GenPlacedList(yyP60->Par.ProcList, NoSymbol, NoTree);
                WriteText("WAITP(");
                WriteLabelValue(lab);
                WriteText(");");
                NewLine();
                WriteLabel(lab);
                EndBlock(yyP60->Par.SpecList);
            }
        }
        return;
    try_rule_25:;

        {
            lab = NewLabel();
            BeginBlock(yyP60->Par.SpecList);
            SetPosition(yyP60->Par.Pos);
            GenParList(yyP60->Par.ProcList, yyP60->Par.PType ? HIPRI : LOPRI);
            WriteText("WAITP(");
            WriteLabelValue(lab);
            WriteText(");");
            NewLine();
            WriteLabel(lab);
            EndBlock(yyP60->Par.SpecList);
        }
        return;

    case kParRep: {
        if (!((IsConstExpr(yyP60->ParRep.Replicator->Replicator.For))))
            goto try_rule_27;
        {
            if (!((ValConstInt(yyP60->ParRep.Replicator->Replicator.For) == 0)))
                goto try_rule_27;
        }
    }
        return;
    try_rule_27:;

        {
            if (!((yyP60->ParRep.PType == xxPlacedPar)))
                goto try_rule_28;
            {
                if (!((UsesFreeVars(yyP60))))
                    goto try_rule_28;
                {
                    if (!((IS_Mode(xxNoFreeVars))))
                        goto try_rule_28;
                    {
                        Message("PLACED PAR uses free variables", xxError, yyP60->ParRep.Pos);
                    }
                }
            }
        }
        return;
    try_rule_28:;

        {
            if (!((yyP60->ParRep.PType == xxPlacedPar)))
                goto try_rule_29;
            {
                lab = NewLabel();
                BeginAtomicBlock(yyP60->ParRep.SpecList, yyP60->ParRep.Replicator, false);
                SetPosition(yyP60->ParRep.Pos);
                GenForLoop(yyP60->ParRep.Replicator);
                WriteText("{");
                Indent();
                NewLine();
                GenPlaced(yyP60->ParRep.Process, yyP60->ParRep.Replicator->Replicator.Sym,
                          yyP60->ParRep.Replicator->Replicator.From);
                SetPosition(yyP60->ParRep.Pos);
                Outdent();
                WriteText("}");
                NewLine();
                EndAtomicBlock(yyP60->ParRep.SpecList);
                WriteText("WAITP(");
                WriteLabelValue(lab);
                WriteText(");");
                NewLine();
                WriteLabel(lab);
                EndBlock(yyP60->ParRep.SpecList);
            }
        }
        return;
    try_rule_29:;

        if (yyP60->ParRep.Process->Kind == kInstance) {
            {
                lab = NewLabel();
                BeginAtomicBlock(yyP60->ParRep.SpecList, yyP60->ParRep.Replicator, false);
                SetPosition(yyP60->ParRep.Pos);
                GenForLoop(yyP60->ParRep.Replicator);
                Indent();
                NewLine();
                if (!((yyP60->ParRep.PType == xxPriPar)))
                    goto try_rule_30;
                {
                    WriteText("if (");
                    CodeSym(yyP60->ParRep.Replicator->Replicator.Sym);
                    WriteText("==");
                    WriteInt(ValConstInt(yyP60->ParRep.Replicator->Replicator.From));
                    WriteText(") ");
                    NewLine();
                    WriteText("{");
                    Indent();
                    NewLine();
                    GenParProc(yyP60->ParRep.Process, yyP60->ParRep.Replicator->Replicator.Sym,
                               HIPRI, yyP60->ParRep.Replicator->Replicator.From);
                    Outdent();
                    WriteText("}");
                    NewLine();
                    SetPosition(yyP60->ParRep.Pos);
                    WriteText("else ");
                    NewLine();
                    if (!((false)))
                        goto try_rule_30;
                }
            }
            return;
        try_rule_30:;

            {
                WriteText("{");
                Indent();
                NewLine();
                GenParProc(yyP60->ParRep.Process, yyP60->ParRep.Replicator->Replicator.Sym, LOPRI,
                           yyP60->ParRep.Replicator->Replicator.From);
                SetPosition(yyP60->ParRep.Pos);
                Outdent();
                WriteText("}");
                NewLine();
                EndAtomicBlock(yyP60->ParRep.SpecList);
                WriteText("WAITP(");
                WriteLabelValue(lab);
                WriteText(");");
                NewLine();
                WriteLabel(lab);
                EndBlock(yyP60->ParRep.SpecList);
            }
            return;
        }
        break;
    }

    {
        WNYI(yyP60, yyP60->Process.Pos);
    }
    return;

    ;
}

static void GenProcList(tTree yyP61)
{
    if (yyP61->Kind == kAProcess) {
        {
            GenProcess(yyP61->AProcess.Process);
            GenProcList(yyP61->AProcess.Next);
        }
        return;
    }
    if (yyP61->Kind == kNoProcess) {
        return;
    }
    PassFailed("GenProcList");
    ;
}

static void GenParList(tTree yyP63, int yyP62)
{
    if (yyP63->Kind == kAProcess) {
        if (yyP63->AProcess.Process->Kind == kInstance) {
            {
                GenParProc(yyP63->AProcess.Process, NoSymbol, yyP62, NoTree);
                GenParList(yyP63->AProcess.Next, LOPRI);
            }
            return;
        }
    }
    if (yyP63->Kind == kNoProcess) {
        return;
    }
    PassFailed("GenParList");
    ;
}

static void GenParProc(tTree yyP67, tSymbol yyP66, int yyP65, tTree yyP64)
{
    tTree Frame;
    {
        if (!((yyP66 != NoSymbol)))
            goto try_rule_1;
        {
            GenParProcParam(Symbol(yyP67->Instance.Sym).Kind->DefProc.Formals,
                            yyP67->Instance.ExprList, yyP67->Instance.Frame->ParFrame.FId, yyP66,
                            yyP64);
            if (!((false)))
                goto try_rule_1;
        }
    }
    return;
try_rule_1:;

    {
        Frame = yyP67->Instance.Frame;
        SetPosition(yyP67->Instance.Pos);
        WriteText("STARTP(");
        if (!((false)))
            goto try_rule_2;
    }
    return;
try_rule_2:;

    {
        if (!((yyP66 == NoSymbol)))
            goto try_rule_3;
        {
            WriteText("&FP->");
            WriteId(Frame->ParFrame.TId);
            WriteText(",");
            WriteSym(yyP67->Instance.Sym);
            WriteText(",&FP->");
            WriteId(Frame->ParFrame.FId);
            WriteText(",\"");
            WriteSym(Frame->CallFrame.Sym);
            WriteText("\",");
            WriteInt(yyP65);
            WriteText(");");
            NewLine();
        }
    }
    return;
try_rule_3:;

    {
        WriteText("&FP->");
        WriteId(Frame->ParFrame.TId);
        WriteText("[");
        CodeSymRef(Symbol(yyP66).Kind, yyP66, false);
        WriteText("-");
        CodeExpr(yyP64);
        WriteText("]");
        WriteText(",");
        WriteSym(yyP67->Instance.Sym);
        WriteText(",&FP->");
        WriteId(Frame->ParFrame.FId);
        WriteText("[");
        CodeSymRef(Symbol(yyP66).Kind, yyP66, false);
        WriteText("-");
        CodeExpr(yyP64);
        WriteText("]");
        WriteText(",\"");
        WriteSym(Frame->CallFrame.Sym);
        WriteText("\",");
        WriteInt(yyP65);
        WriteText(");");
        NewLine();
    }
    return;

    ;
}

static void GenPlacedList(tTree yyP70, tSymbol yyP69, tTree yyP68)
{
    if (yyP70->Kind == kAProcess) {
        {
            GenPlaced(yyP70->AProcess.Process, yyP69, yyP68);
            GenPlacedList(yyP70->AProcess.Next, yyP69, yyP68);
        }
        return;
    }
    if (yyP70->Kind == kNoProcess) {
        return;
    }
    PassFailed("GenPlacedList");
    ;
}

static void GenPlaced(tTree yyP73, tSymbol yyP72, tTree yyP71)
{
    tFrame Frame;
    if (yyP73->Kind == kPar) {
        {
            BeginBlock(yyP73->Par.SpecList);
            SetPosition(yyP73->Par.Pos);
            GenPlacedList(yyP73->Par.ProcList, yyP72, yyP71);
            EndBlock(yyP73->Par.SpecList);
        }
        return;
    }
    if (yyP73->Kind == kParRep) {
        {
            if (!((yyP72 == NoSymbol)))
                goto try_rule_2;
            {
                BeginAtomicBlock(yyP73->ParRep.SpecList, yyP73->ParRep.Replicator, false);
                SetPosition(yyP73->ParRep.Pos);
                GenForLoop(yyP73->ParRep.Replicator);
                WriteText("{");
                Indent();
                NewLine();
                GenPlaced(yyP73->ParRep.Process, yyP73->ParRep.Replicator->Replicator.Sym,
                          yyP73->ParRep.Replicator->Replicator.From);
                SetPosition(yyP73->ParRep.Pos);
                Outdent();
                WriteText("}");
                NewLine();
                EndAtomicBlock(yyP73->ParRep.SpecList);
            }
        }
        return;
    try_rule_2:;

        {
            WNYI(yyP73, yyP73->ParRep.Pos);
        }
        return;
    }
    if (yyP73->Kind == kProcessor) {
        if (yyP73->Processor.Process->Kind == kInstance) {
            {
                if (!((yyP72 != NoSymbol)))
                    goto try_rule_4;
                {
                    GenParProcParam(
                        Symbol(yyP73->Processor.Process->Instance.Sym).Kind->DefProc.Formals,
                        yyP73->Processor.Process->Instance.ExprList,
                        yyP73->Processor.Process->Instance.Frame->ParFrame.FId, yyP72, yyP71);
                    if (!((false)))
                        goto try_rule_4;
                }
            }
            return;
        try_rule_4:;

            {
                Frame = yyP73->Processor.Process->Instance.Frame;
                SetPosition(yyP73->Processor.Process->Instance.Pos);
                WriteText("PLACED_STARTP(");
                CodePlacedExpr(yyP73->Processor.Expr, yyP72, yyP71);
                WriteText(",");
                if (!((false)))
                    goto try_rule_5;
            }
            return;
        try_rule_5:;

            {
                if (!((yyP72 == NoSymbol)))
                    goto try_rule_6;
                {
                    WriteText("&FP->");
                    WriteId(Frame->ParFrame.TId);
                    WriteText(",");
                    WriteSym(yyP73->Processor.Process->Instance.Sym);
                    WriteText(",&FP->");
                    WriteId(Frame->ParFrame.FId);
                    WriteText(",\"");
                    WriteSym(Frame->CallFrame.Sym);
                    WriteText("\");");
                    NewLine();
                }
            }
            return;
        try_rule_6:;

            {
                WriteText("&FP->");
                WriteId(Frame->ParFrame.TId);
                WriteText("[");
                CodeSym(yyP72);
                WriteText("-");
                CodeExpr(yyP71);
                WriteText("]");
                WriteText(",");
                WriteSym(yyP73->Processor.Process->Instance.Sym);
                WriteText(",&FP->");
                WriteId(Frame->ParFrame.FId);
                WriteText("[");
                CodeSym(yyP72);
                WriteText("-");
                CodeExpr(yyP71);
                WriteText("]");
                WriteText(",\"");
                WriteSym(Frame->CallFrame.Sym);
                WriteText("\");");
                NewLine();
            }
            return;
        }
    }
    {
        WNYI(yyP73, yyP73->Process.Pos);
    }
    return;

    ;
}

static void CodePlacedExpr(tTree EX, tSymbol yyP75, tTree yyP74)
{
    if (EX->Kind == kElementalExpr) {
        if (Tree_IsType(EX->ElementalExpr.Elemental, kIdentifier)) {
            {
                CodeSym(yyP75);
                WriteText("-");
                CodeExpr(yyP74);
            }
            return;
        }
    }
    if (EX->Kind == kConst) {
        {
            CodeExpr(EX);
        }
        return;
    }
    {
        WNYI(EX, EX->Expr.Pos);
    }
    return;

    ;
}

static void GenParProcParam(tTree yyP80, tTree yyP79, tIdent yyP78, tSymbol yyP77, tTree yyP76)
{
    if (yyP80->Kind == kAFormal) {
        if (yyP80->AFormal.By->Kind == kByVal) {
            if (yyP79->Kind == kAnExpr) {
                {
                    WriteText("FP->");
                    WriteId(yyP78);
                    WriteText("[");
                    CodeSymRef(Symbol(yyP77).Kind, yyP77, false);
                    WriteText("-");
                    CodeExpr(yyP76);
                    WriteText("]");
                    WriteText(".");
                    WriteSym(yyP80->AFormal.Sym);
                    WriteText("=");
                    CodeExpr(yyP79->AnExpr.Expr);
                    WriteText(";");
                    NewLine();
                }
                return;
            }
        }
    }
    PassFailed("GenParProcParam");
    ;
}

static void GenEnableAltType(tTree yyP81)
{
    if (yyP81->Kind == kAlt) {
        {
            GenEnableAltList(yyP81->Alt.AltList);
        }
        return;
    }
    if (yyP81->Kind == kAltRep) {
        {
            SetPosition(yyP81->AltRep.Pos);
            GenForLoop(yyP81->AltRep.Replicator);
            WriteText("{");
            Indent();
            NewLine();
            GenEnableAltList(yyP81->AltRep.AltList);
            SetPosition(yyP81->AltRep.Pos);
            Outdent();
            WriteText("}");
            NewLine();
        }
        return;
    }
    PassFailed("GenEnableAltType");
    ;
}

static void GenEnableAltList(tTree yyP82)
{
    if (yyP82->Kind == kNoAlt) {
        return;
    }
    if (yyP82->Kind == kAnAlt) {
        {
            BeginBlock(yyP82->AnAlt.SpecList);
            GenEnableGuard(yyP82->AnAlt.Guard);
            GenEnableAltList(yyP82->AnAlt.Next);
            EndBlock(yyP82->AnAlt.SpecList);
        }
        return;
    }
    if (yyP82->Kind == kANewAlt) {
        {
            BeginBlock(yyP82->ANewAlt.SpecList);
            GenLocalInits(yyP82->ANewAlt.AltType->AltType.SpecList);
            GenEnableAltType(yyP82->ANewAlt.AltType);
            GenEnableAltList(yyP82->ANewAlt.Next);
            GenResults(yyP82->ANewAlt.AltType->AltType.SpecList);
            EndBlock(yyP82->ANewAlt.SpecList);
        }
        return;
    }
    PassFailed("GenEnableAltList");
    ;
}

static void GenEnableGuard(tTree yyP83)
{
    if (yyP83->Kind == kAltInput) {
        {
            if (!((IsTimer(yyP83->AltInput.Input->Input.Element))))
                goto try_rule_1;
            {
                WriteText("ENBS(");
                CodeExpr(yyP83->AltInput.Expr);
                WriteText(");");
                NewLine();
            }
        }
        return;
    try_rule_1:;

        {
            WriteText("ENBC(");
            CodeExpr(yyP83->AltInput.Expr);
            WriteText(",");
            CodeChannelElement(yyP83->AltInput.Input->Input.Element, false);
            WriteText(");");
            NewLine();
        }
        return;
    }
    if (yyP83->Kind == kAltTimer) {
        {
            WriteText("ENBT(");
            CodeExpr(yyP83->AltTimer.Expr);
            WriteText(",");
            CodeExpr(yyP83->AltTimer.After->After.Expr);
            WriteText(");");
            NewLine();
        }
        return;
    }
    if (yyP83->Kind == kAltCaseIn) {
        {
            WriteText("ENBC(");
            CodeExpr(yyP83->AltCaseIn.Expr);
            WriteText(",");
            CodeChannelElement(yyP83->AltCaseIn.CaseIn->CaseIn.Element, false);
            WriteText(");");
            NewLine();
        }
        return;
    }
    if (yyP83->Kind == kNoInput) {
        {
            WriteText("ENBS(");
            CodeExpr(yyP83->NoInput.Expr);
            WriteText(");");
            NewLine();
        }
        return;
    }
    PassFailed("GenEnableGuard");
    ;
}

static void GenDisableAltType(tTree yyP84)
{
    if (yyP84->Kind == kAlt) {
        {
            GenDisableAltList(yyP84->Alt.AltList);
        }
        return;
    }
    if (yyP84->Kind == kAltRep) {
        {
            WriteText("{");
            Indent();
            NewLine();
            WriteText("BOOL OLDTMP = TMP;");
            NewLine();
            GenForLoop(yyP84->AltRep.Replicator);
            WriteText("{");
            Indent();
            NewLine();
            GenDisableAltList(yyP84->AltRep.AltList);
            WriteText("if (TMP && (!OLDTMP))");
            GenAltSelect(yyP84->AltRep.Replicator);
            WriteText(" = ");
            GenAltIndex(yyP84->AltRep.Replicator);
            WriteText(";");
            NewLine();
            WriteText("OLDTMP=TMP;");
            NewLine();
            Outdent();
            WriteText("}");
            NewLine();
            Outdent();
            WriteText("}");
            NewLine();
        }
        return;
    }
    PassFailed("GenDisableAltType");
    ;
}

static void GenDisableAltList(tTree yyP85)
{
    if (yyP85->Kind == kNoAlt) {
        return;
    }
    if (yyP85->Kind == kAnAlt) {
        {
            BeginBlock(yyP85->AnAlt.SpecList);
            yyP85->AnAlt.Label = NewLabel();
            GenDisableGuard(yyP85->AnAlt.Guard, yyP85->AnAlt.Label);
            GenDisableAltList(yyP85->AnAlt.Next);
            EndBlock(yyP85->AnAlt.SpecList);
        }
        return;
    }
    if (yyP85->Kind == kANewAlt) {
        {
            BeginBlock(yyP85->ANewAlt.SpecList);
            GenLocalInits(yyP85->ANewAlt.AltType->AltType.SpecList);
            GenDisableAltType(yyP85->ANewAlt.AltType);
            GenDisableAltList(yyP85->ANewAlt.Next);
            GenResults(yyP85->ANewAlt.AltType->AltType.SpecList);
            EndBlock(yyP85->ANewAlt.SpecList);
        }
        return;
    }
    PassFailed("GenDisableAltList");
    ;
}

static void GenDisableGuard(tTree yyP87, int yyP86)
{
    if (yyP87->Kind == kAltInput) {
        {
            if (!((IsTimer(yyP87->AltInput.Input->Input.Element))))
                goto try_rule_1;
            {
                WriteText("TMP |= ");
                WriteText("DISS(");
                WriteLabelValue(yyP86);
                WriteText(",");
                CodeExpr(yyP87->AltInput.Expr);
                WriteText(");");
                NewLine();
            }
        }
        return;
    try_rule_1:;

        {
            WriteText("TMP |= ");
            WriteText("DISC(");
            WriteLabelValue(yyP86);
            WriteText(",");
            CodeExpr(yyP87->AltInput.Expr);
            WriteText(",");
            CodeChannelElement(yyP87->AltInput.Input->Input.Element, false);
            WriteText(");");
            NewLine();
        }
        return;
    }
    if (yyP87->Kind == kAltTimer) {
        {
            WriteText("TMP |= ");
            WriteText("DIST(");
            WriteLabelValue(yyP86);
            WriteText(",");
            CodeExpr(yyP87->AltTimer.Expr);
            WriteText(",");
            CodeExpr(yyP87->AltTimer.After->After.Expr);
            WriteText(");");
            NewLine();
        }
        return;
    }
    if (yyP87->Kind == kAltCaseIn) {
        {
            WriteText("TMP |= ");
            WriteText("DISC(");
            WriteLabelValue(yyP86);
            WriteText(",");
            CodeExpr(yyP87->AltCaseIn.Expr);
            WriteText(",");
            CodeChannelElement(yyP87->AltCaseIn.CaseIn->CaseIn.Element, false);
            WriteText(");");
            NewLine();
        }
        return;
    }
    if (yyP87->Kind == kNoInput) {
        {
            WriteText("TMP |= ");
            WriteText("DISS(");
            WriteLabelValue(yyP86);
            WriteText(",");
            CodeExpr(yyP87->NoInput.Expr);
            WriteText(");");
            NewLine();
        }
        return;
    }
    PassFailed("GenDisableGuard");
    ;
}

static void GenAssignRepsAltType(tTree yyP88)
{
    if (yyP88->Kind == kAlt) {
        {
            GenAssignRepsAltList(yyP88->Alt.AltList);
        }
        return;
    }
    if (yyP88->Kind == kAltRep) {
        {
            GenAltIndex(yyP88->AltRep.Replicator);
            WriteText(" = ");
            GenAltSelect(yyP88->AltRep.Replicator);
            WriteText(";");
            NewLine();
            GenAssignRepsAltList(yyP88->AltRep.AltList);
        }
        return;
    }
    PassFailed("GenAssignRepsAltType");
    ;
}

static void GenAssignRepsAltList(tTree yyP89)
{
    if (yyP89->Kind == kNoAlt) {
        return;
    }
    if (yyP89->Kind == kAnAlt) {
        {
            GenAssignRepsAltList(yyP89->AnAlt.Next);
        }
        return;
    }
    if (yyP89->Kind == kANewAlt) {
        {
            GenAssignRepsAltType(yyP89->ANewAlt.AltType);
            GenAssignRepsAltList(yyP89->ANewAlt.Next);
        }
        return;
    }
    PassFailed("GenAssignRepsAltList");
    ;
}

static tTree BuildRevSpecList(tTree yyP91, tTree yyP90)
{
    if (yyP90->Kind == kNoSpec) {
        return yyP91;
    }
    if (yyP90->Kind == kASpec) {
        {
            {
                tTree yyV1;
                yyV1 = MakeTree(kASpec);
                yyV1->ASpec.Spec = yyP90->ASpec.Spec;
                yyV1->ASpec.Next = yyP91;
                return BuildRevSpecList(yyV1, yyP90->ASpec.Next);
            }
        }
    }
    PassFailed("BuildRevSpecList");
}

static void GenCodeAltType(tTree yyP94, int yyP93, tTree yyP92)
{
    if (yyP94->Kind == kAlt) {
        {
            GenCodeAltList(yyP94->Alt.AltList, yyP93, yyP92);
        }
        return;
    }
    if (yyP94->Kind == kAltRep) {
        {
            GenCodeAltList(yyP94->AltRep.AltList, yyP93, yyP92);
        }
        return;
    }
    PassFailed("GenCodeAltType");
    ;
}

static void GenCodeAltList(tTree yyP97, int yyP96, tTree yyP95)
{
    tTree UnreversedSL;
    if (yyP97->Kind == kNoAlt) {
        return;
    }
    if (yyP97->Kind == kAnAlt) {
        {
            WriteLabel(yyP97->AnAlt.Label);
            UnreversedSL = ReverseTree(yyP95);
            GenLocalInits(UnreversedSL);
            BeginBlock(yyP97->AnAlt.SpecList);
            GenCodeGuard(yyP97->AnAlt.Guard);
            EndBlock(yyP97->AnAlt.SpecList);
            GenResults(UnreversedSL);
            WriteText("GOTO(");
            WriteLabelValue(yyP96);
            WriteText(");");
            ReverseTree(UnreversedSL);
            GenCodeAltList(yyP97->AnAlt.Next, yyP96, yyP95);
        }
        return;
    }
    if (yyP97->Kind == kANewAlt) {
        {
            GenCodeAltType(yyP97->ANewAlt.AltType, yyP96,
                           BuildRevSpecList(BuildRevSpecList(yyP95, yyP97->ANewAlt.SpecList),
                                            yyP97->ANewAlt.AltType->AltType.SpecList));
            GenCodeAltList(yyP97->ANewAlt.Next, yyP96, yyP95);
        }
        return;
    }
    PassFailed("GenCodeAltList");
    ;
}

static void GenCodeGuard(tTree yyP98)
{
    int lab;
    if (yyP98->Kind == kAltInput) {
        {
            BeginBlock(yyP98->AltInput.Input->Input.SpecList);
            GenInput(yyP98->AltInput.Input->Input.Element,
                     ElementType(yyP98->AltInput.Input->Input.Element),
                     yyP98->AltInput.Input->Input.ExprList);
            GenProcess(yyP98->AltInput.Process);
            EndBlock(yyP98->AltInput.Input->Input.SpecList);
        }
        return;
    }
    if (yyP98->Kind == kAltTimer) {
        {
            BeginBlock(yyP98->AltTimer.After->After.SpecList);
            GenProcess(yyP98->AltTimer.Process);
            EndBlock(yyP98->AltTimer.After->After.SpecList);
        }
        return;
    }
    if (yyP98->Kind == kAltCaseIn) {
        {
            lab = NewLabel();
            BeginBlock(yyP98->AltCaseIn.CaseIn->CaseIn.SpecList);
            WriteText("INPUT1(");
            CodeChannelElement(yyP98->AltCaseIn.CaseIn->CaseIn.Element, false);
            WriteText(",&FP->_Header.Temp.VBYTE,");
            WriteLabelValue(lab);
            WriteText(");");
            NewLine();
            WriteLabel(lab);
            lab = NewLabel();
            WriteText("switch(FP->_Header.Temp.VBYTE)");
            NewLine();
            WriteText("{");
            NewLine();
            Indent();
            GenCaseInSwitches(yyP98->AltCaseIn.CaseIn->CaseIn.CaseList);
            Outdent();
            WriteText("}");
            NewLine();
            WriteText("break;");
            NewLine();
            GenCaseInCode(yyP98->AltCaseIn.CaseIn->CaseIn.CaseList,
                          yyP98->AltCaseIn.CaseIn->CaseIn.Element, lab);
            WriteLabel(lab);
            EndBlock(yyP98->AltCaseIn.CaseIn->CaseIn.SpecList);
        }
        return;
    }
    if (yyP98->Kind == kNoInput) {
        {
            GenProcess(yyP98->NoInput.Process);
        }
        return;
    }
    PassFailed("GenCodeGuard");
    ;
}

static void GenIfType(tTree yyP100, int yyP99)
{
    int le, ls;
    if (yyP100->Kind == kIf) {
        {
            BeginBlock(yyP100->If.SpecList);
            SetPosition(yyP100->If.Pos);
            GenIfList(yyP100->If.ChoiceList, yyP99);
            EndBlock(yyP100->If.SpecList);
        }
        return;
    }
    if (yyP100->Kind == kIfRep) {
        {
            le = GenRepStart(yyP100->IfRep.Replicator);
            ls = NewLabel();
            WriteLabel(ls);
            BeginBlock(yyP100->IfRep.SpecList);
            SetPosition(yyP100->IfRep.Pos);
            GenIfList(yyP100->IfRep.ChoiceList, yyP99);
            GenRepEnd(yyP100->IfRep.Replicator, ls, le);
            EndBlock(yyP100->IfRep.SpecList);
        }
        return;
    }
    PassFailed("GenIfType");
    ;
}

static void GenIfList(tTree yyP102, int yyP101)
{
    int nlab;
    if (yyP102->Kind == kAChoice) {
        if (yyP102->AChoice.ExprList->Kind == kAnExpr) {
            if (yyP102->AChoice.ExprList->AnExpr.Next->Kind == kNoExpr) {
                {
                    nlab = NewLabel();
                    BeginBlock(yyP102->AChoice.SpecList);
                    SetPosition(yyP102->AChoice.ExprList->AnExpr.Expr->Expr.Pos);
                    WriteText("if (!");
                    CodeExpr(yyP102->AChoice.ExprList->AnExpr.Expr);
                    WriteText(") GOTO(");
                    WriteLabelValue(nlab);
                    WriteText(");");
                    NewLine();
                    GenProcess(yyP102->AChoice.Process);
                    EndBlock(yyP102->AChoice.SpecList);
                    WriteText("GOTO(");
                    WriteLabelValue(yyP101);
                    WriteText(");");
                    NewLine();
                    WriteLabel(nlab);
                    GenIfList(yyP102->AChoice.Next, yyP101);
                }
                return;
            }
        }
    }
    if (yyP102->Kind == kANewIf) {
        {
            BeginBlock(yyP102->ANewIf.SpecList);
            GenIfType(yyP102->ANewIf.IfType, yyP101);
            GenIfList(yyP102->ANewIf.Next, yyP101);
            EndBlock(yyP102->ANewIf.SpecList);
        }
        return;
    }
    if (yyP102->Kind == kNoChoice) {
        return;
    }
    PassFailed("GenIfList");
    ;
}

static void GenIfTypeAtomic(tTree yyP104, bool yyP103)
{
    if (yyP104->Kind == kIf) {
        {
            BeginAtomicBlock(yyP104->If.SpecList, NoTree, false);
            SetPosition(yyP104->If.Pos);
            GenIfListAtomic(yyP104, yyP104->If.ChoiceList, yyP103);
            EndAtomicBlock(yyP104->If.SpecList);
        }
        return;
    }
    if (yyP104->Kind == kIfRep) {
        {
            BeginAtomicBlock(yyP104->IfRep.SpecList, yyP104->IfRep.Replicator, false);
            SetPosition(yyP104->IfRep.Pos);
            GenForLoop(yyP104->IfRep.Replicator);
            WriteText("{");
            Indent();
            GenIfListAtomic(yyP104, yyP104->IfRep.ChoiceList, true);
            WriteText("break;");
            NewLine();
            Outdent();
            WriteText("}");
            NewLine();
            GenForCheck(yyP104->IfRep.Replicator);
            if (!((false)))
                goto try_rule_2;
        }
        return;
    try_rule_2:;

        {
            if (!((BackIfType(yyP104) != NULL)))
                goto try_rule_3;
            {
                GenIfListAtomic(BackIfType(yyP104), BackChoiceList(yyP104), yyP103);
                EndAtomicBlock(yyP104->IfRep.SpecList);
            }
        }
        return;
    try_rule_3:;

        if (yyP103 == false) {
            {
                WriteText("{");
                Indent();
                WriteText("SETERR(MSG_IF);");
                Outdent();
                WriteText("}");
                NewLine();
                EndAtomicBlock(yyP104->IfRep.SpecList);
            }
            return;
        }
        if (yyP103 == true) {
            {
                WriteText("{");
                Indent();
                WriteText("continue;");
                Outdent();
                WriteText("}");
                NewLine();
                EndAtomicBlock(yyP104->IfRep.SpecList);
            }
            return;
        }
    }
    PassFailed("GenIfTypeAtomic");
    ;
}

static void GenIfListAtomic(tTree yyP107, tTree yyP106, bool yyP105)
{
    if (yyP106->Kind == kAChoice) {
        if (yyP106->AChoice.ExprList->Kind == kAnExpr) {
            if (yyP106->AChoice.ExprList->AnExpr.Next->Kind == kNoExpr) {
                {
                    BeginAtomicBlock(yyP106->AChoice.SpecList, NoTree, false);
                    SetPosition(yyP106->AChoice.ExprList->AnExpr.Expr->Expr.Pos);
                    WriteText("if (");
                    CodeExpr(yyP106->AChoice.ExprList->AnExpr.Expr);
                    WriteText(")");
                    NewLine();
                    WriteText("{");
                    Indent();
                    GenProcess(yyP106->AChoice.Process);
                    Outdent();
                    WriteText("}");
                    NewLine();
                    WriteText("else");
                    NewLine();
                    GenIfListAtomic(yyP107, yyP106->AChoice.Next, yyP105);
                    EndAtomicBlock(yyP106->AChoice.SpecList);
                }
                return;
            }
        }
    }
    if (yyP106->Kind == kANewIf) {
        if (yyP106->ANewIf.IfType->Kind == kIf) {
            {
                BeginAtomicBlock(yyP106->ANewIf.SpecList, NoTree, false);
                SetPosition(yyP106->ANewIf.IfType->If.Pos);
                BackIfType(yyP106->ANewIf.IfType) = yyP107;
                BackChoiceList(yyP106->ANewIf.IfType) = yyP106->ANewIf.Next;
                GenIfTypeAtomic(yyP106->ANewIf.IfType, yyP105);
                EndAtomicBlock(yyP106->ANewIf.SpecList);
            }
            return;
        }
        if (yyP106->ANewIf.IfType->Kind == kIfRep) {
            {
                BeginAtomicBlock(yyP106->ANewIf.SpecList, NoTree, false);
                SetPosition(yyP106->ANewIf.IfType->IfRep.Pos);
                BackIfType(yyP106->ANewIf.IfType) = yyP107;
                BackChoiceList(yyP106->ANewIf.IfType) = yyP106->ANewIf.Next;
                GenIfTypeAtomic(yyP106->ANewIf.IfType, yyP105);
                EndAtomicBlock(yyP106->ANewIf.SpecList);
            }
            return;
        }
    }
    if (yyP106->Kind == kNoChoice) {
        {
            if (!((BackIfType(yyP107) != NULL)))
                goto try_rule_4;
            {
                if (!((Tree_IsType(yyP107, kIf))))
                    goto try_rule_4;
                {
                    GenIfListAtomic(BackIfType(yyP107), BackChoiceList(yyP107), yyP105);
                }
            }
        }
        return;
    try_rule_4:;

        if (yyP105 == false) {
            {
                WriteText("{");
                Indent();
                WriteText("SETERR(MSG_IF);");
                Outdent();
                WriteText("}");
                NewLine();
            }
            return;
        }
        if (yyP105 == true) {
            {
                WriteText("{");
                Indent();
                WriteText("continue;");
                Outdent();
                WriteText("}");
                NewLine();
            }
            return;
        }
    }
    PassFailed("GenIfListAtomic");
    ;
}

static void GenCaseSwitches(tTree yyP109, bool yyP108)
{
    int nlab;
    if (yyP109->Kind == kAChoice) {
        if (yyP109->AChoice.ExprList->Kind == kAnExpr) {
            if (yyP109->AChoice.ExprList->AnExpr.Expr->Kind == kDefault) {
                {
                    nlab = NewLabel();
                    WriteText("default: GOTO(");
                    WriteLabelValue(nlab);
                    WriteText(");");
                    NewLine();
                    yyP109->AChoice.Label = nlab;
                    GenCaseSwitches(yyP109->AChoice.Next, true);
                }
                return;
            }
        }
        {
            nlab = NewLabel();
            GenCaseExprList(yyP109->AChoice.ExprList);
            WriteText("GOTO (");
            WriteLabelValue(nlab);
            WriteText(");");
            NewLine();
            yyP109->AChoice.Label = nlab;
            GenCaseSwitches(yyP109->AChoice.Next, yyP108);
        }
        return;
    }
    if (yyP109->Kind == kNoChoice) {
        if (yyP108 == false) {
            {
                WriteText("default: SETERR(MSG_CASE);");
                NewLine();
            }
            return;
        }
        return;
    }
    PassFailed("GenCaseSwitches");
    ;
}

static void GenCaseExprList(tTree yyP110)
{
    if (yyP110->Kind == kAnExpr) {
        {
            WriteText("case ");
            CodeExpr(yyP110->AnExpr.Expr);
            WriteText(": ");
            GenCaseExprList(yyP110->AnExpr.Next);
        }
        return;
    }
    if (yyP110->Kind == kNoExpr) {
        return;
    }
    PassFailed("GenCaseExprList");
    ;
}

static void GenCaseCode(tTree yyP112, int yyP111)
{
    if (yyP112->Kind == kAChoice) {
        {
            WriteLabel(yyP112->AChoice.Label);
            BeginBlock(yyP112->AChoice.SpecList);
            GenProcess(yyP112->AChoice.Process);
            EndBlock(yyP112->AChoice.SpecList);
            WriteText("GOTO(");
            WriteLabelValue(yyP111);
            WriteText(");");
            NewLine();
            GenCaseCode(yyP112->AChoice.Next, yyP111);
        }
        return;
    }
    if (yyP112->Kind == kNoChoice) {
        return;
    }
    PassFailed("GenCaseCode");
    ;
}

static void GenCaseAtomic(tTree yyP114, bool yyP113)
{
    if (yyP114->Kind == kAChoice) {
        if (yyP114->AChoice.ExprList->Kind == kAnExpr) {
            if (yyP114->AChoice.ExprList->AnExpr.Expr->Kind == kDefault) {
                {
                    WriteText("default: ");
                    NewLine();
                    BeginAtomicBlock(yyP114->AChoice.SpecList, NoTree, false);
                    GenProcess(yyP114->AChoice.Process);
                    EndAtomicBlock(yyP114->AChoice.SpecList);
                    WriteText("break;");
                    NewLine();
                    GenCaseAtomic(yyP114->AChoice.Next, true);
                }
                return;
            }
        }
        {
            GenCaseExprList(yyP114->AChoice.ExprList);
            NewLine();
            BeginAtomicBlock(yyP114->AChoice.SpecList, NoTree, false);
            GenProcess(yyP114->AChoice.Process);
            EndAtomicBlock(yyP114->AChoice.SpecList);
            WriteText("break;");
            NewLine();
            GenCaseAtomic(yyP114->AChoice.Next, yyP113);
        }
        return;
    }
    if (yyP114->Kind == kNoChoice) {
        if (yyP113 == false) {
            {
                WriteText("default: SETERR(MSG_CASE);");
                NewLine();
            }
            return;
        }
        return;
    }
    PassFailed("GenCaseAtomic");
    ;
}

static void GenCaseInSwitches(tTree yyP115)
{
    int nlab;
    if (yyP115->Kind == kACase) {
        if (yyP115->ACase.Next->Kind == kNoCase) {
            if (yyP115->ACase.ExprList->Kind == kAnExpr) {
                if (yyP115->ACase.ExprList->AnExpr.Expr->Kind == kDefault) {
                    {
                        nlab = NewLabel();
                        WriteText("default: GOTO(");
                        WriteLabelValue(nlab);
                        WriteText(");");
                        NewLine();
                        yyP115->ACase.Label = nlab;
                    }
                    return;
                }
            }
        }
        if (yyP115->ACase.ExprList->Kind == kAnExpr) {
            if (yyP115->ACase.ExprList->AnExpr.Expr->Kind == kElementalExpr) {
                if (Tree_IsType(yyP115->ACase.ExprList->AnExpr.Expr->ElementalExpr.Elemental,
                                kElement)) {
                    {
                        nlab = NewLabel();
                        WriteText("case ");
                        CodeElement(yyP115->ACase.ExprList->AnExpr.Expr->ElementalExpr.Elemental,
                                    false);
                        WriteText(": ");
                        WriteText("GOTO (");
                        WriteLabelValue(nlab);
                        WriteText(");");
                        NewLine();
                        yyP115->ACase.Label = nlab;
                        GenCaseInSwitches(yyP115->ACase.Next);
                    }
                    return;
                }
            }
        }
    }
    if (yyP115->Kind == kNoCase) {
        {
            WriteText("default: SETERR(MSG_CASEIN);");
            NewLine();
        }
        return;
    }
    PassFailed("GenCaseInSwitches");
    ;
}

static void GenCaseInCode(tTree yyP118, tTree yyP117, int yyP116)
{
    if (yyP118->Kind == kACase) {
        if (yyP118->ACase.ExprList->Kind == kAnExpr) {
            {
                WriteLabel(yyP118->ACase.Label);
                BeginBlock(yyP118->ACase.SpecList);
                SetPosition(yyP118->ACase.ExprList->AnExpr.Expr->Expr.Pos);
                GenInput(yyP117, ElementType(yyP117), yyP118->ACase.ExprList->AnExpr.Next);
                GenProcess(yyP118->ACase.Process);
                EndBlock(yyP118->ACase.SpecList);
                WriteText("GOTO(");
                WriteLabelValue(yyP116);
                WriteText(");");
                NewLine();
                GenCaseInCode(yyP118->ACase.Next, yyP117, yyP116);
            }
            return;
        }
    }
    if (yyP118->Kind == kNoCase) {
        return;
    }
    PassFailed("GenCaseInCode");
    ;
}

static void GenSetScope(tSymbol yyP119)
{
    {
        if (!((IS_Mode(xxOccamDebug))))
            goto try_rule_1;
        {
            if (!((yyP119 <= OccSymSize)))
                goto try_rule_1;
            {
                WriteStr("SETSCOPE(");
                WriteInt(yyP119 - 1);
                WriteText(");");
                NewLine();
            }
        }
    }
    return;
try_rule_1:;

    return;

    ;
}

static void GenSetListScope(tTree yyP120)
{
    if (yyP120->Kind == kAnId) {
        if (yyP120->AnId.Next->Kind == kNoId) {
            {
                GenSetScope(yyP120->AnId.Sym);
            }
            return;
        }
        {
            GenSetListScope(yyP120->AnId.Next);
        }
        return;
    }
    if (yyP120->Kind == kNoId) {
        return;
    }
    if (yyP120->Kind == kAFormal) {
        if (Tree_IsType(yyP120->AFormal.Next, kNoFormal)) {
            {
                GenSetScope(yyP120->AFormal.Sym);
            }
            return;
        }
        {
            GenSetListScope(yyP120->AFormal.Next);
        }
        return;
    }
    if (Tree_IsType(yyP120, kNoFormal)) {
        return;
    }
    PassFailed("GenSetListScope");
    ;
}

static void GenLocalSpecs(tTree yyP121)
{
    if (yyP121->Kind == kASpec) {
        {
            SetPosition(yyP121->ASpec.Spec->Spec.Pos);
            GenLocalSpec(yyP121->ASpec.Spec);
            GenLocalSpecs(yyP121->ASpec.Next);
        }
        return;
    }
    if (yyP121->Kind == kNoSpec) {
        return;
    }
    PassFailed("GenLocalSpecs");
    ;
}

static void GenLocalSpec(tTree SP)
{
    if (SP->Kind == kDecl) {
        {
            GenLocalIdList(SP->Decl.Type, SP->Decl.IdList);
            if (!((false)))
                goto try_rule_1;
        }
        return;
    try_rule_1:;
    }
    if (SP->Kind == kVal) {
        {
            if (!((IsLocal(SP->Val.Sym))))
                goto try_rule_2;
            {
                DoBlock();
                GenSpecState(SP);
            }
        }
        return;
    try_rule_2:;
    }
    if (Tree_IsType(SP, kValRetypes)) {
        {
            if (!((IsLocal(SP->ValRetypes.Sym))))
                goto try_rule_3;
            {
                DoBlock();
                GenSpecState(SP);
            }
        }
        return;
    try_rule_3:;
    }
    if (Tree_IsType(SP, kRetypes)) {
        {
            if (!((IsLocal(SP->Retypes.Sym))))
                goto try_rule_4;
            {
                DoBlock();
                GenSpecState(SP);
            }
        }
        return;
    try_rule_4:;
    }
    if (SP->Kind == kIs) {
        {
            if (!((IsLocal(SP->Is.Sym))))
                goto try_rule_5;
            {
                DoBlock();
                GenSpecState(SP);
            }
        }
        return;
    try_rule_5:;
    }
    return;

    ;
}

static void GenLocalRep(tTree yyP122)
{
    {
        if (!((IsLocal(yyP122->Replicator.Sym))))
            goto try_rule_1;
        {
            if (!((IsConstInt(yyP122->Replicator.From))))
                goto try_rule_1;
            {
                if (!((IsConstInt(yyP122->Replicator.For))))
                    goto try_rule_1;
                {
                    DoBlock();
                    WriteText("INT ");
                    WriteSym(yyP122->Replicator.Sym);
                    WriteText(";");
                    NewLine();
                    ReplaceSymId(
                        yyP122->Replicator.Sym,
                        PrefixId(CurSpec().PrefixId, Symbol(yyP122->Replicator.Sym).CId, '.'));
                }
            }
        }
    }
    return;
try_rule_1:;

    {
        if (!((IsLocal(yyP122->Replicator.Sym))))
            goto try_rule_2;
        {
            DoBlock();
            WriteText("INT ");
            WriteSym(yyP122->Replicator.Sym);
            WriteText(";");
            NewLine();
            WriteText("INT ");
            WriteSym(yyP122->Replicator.Sym);
            WriteText("_End;");
            NewLine();
            ReplaceSymId(yyP122->Replicator.Sym,
                         PrefixId(CurSpec().PrefixId, Symbol(yyP122->Replicator.Sym).CId, '.'));
        }
    }
    return;
try_rule_2:;

    PassFailed("GenLocalRep");
    ;
}

static void GenLocalIdList(tTree yyP124, tTree yyP123)
{
    if (yyP123->Kind == kAnId) {
        {
            if (!((IsLocal(yyP123->AnId.Sym))))
                goto try_rule_1;
            {
                DoBlock();
                GenDeclSym(yyP124, yyP123->AnId.Sym, false);
                GenLocalIdList(yyP124, yyP123->AnId.Next);
            }
        }
        return;
    try_rule_1:;

        {
            GenLocalIdList(yyP124, yyP123->AnId.Next);
        }
        return;
    }
    if (yyP123->Kind == kNoId) {
        return;
    }
    PassFailed("GenLocalIdList");
    ;
}

static void GenLocalInits(tTree yyP125)
{
    if (yyP125->Kind == kASpec) {
        {
            SetPosition(yyP125->ASpec.Spec->Spec.Pos);
            GenLocalInit(yyP125->ASpec.Spec);
            GenLocalInits(yyP125->ASpec.Next);
        }
        return;
    }
    if (yyP125->Kind == kNoSpec) {
        return;
    }
    PassFailed("GenLocalInits");
    ;
}

static void GenLocalInit(tTree SP)
{
    if (SP->Kind == kDecl) {
        if (SP->Decl.Type->Kind == kChan) {
            {
                GenSetListScope(SP->Decl.IdList);
                GenInitChanList(SP->Decl.IdList);
            }
            return;
        }
        if (Tree_IsType(SP->Decl.Type, kArray)) {
            {
                if (!((IsChanType(SP->Decl.Type))))
                    goto try_rule_2;
                {
                    GenSetListScope(SP->Decl.IdList);
                    GenInitChanArrayList(SP->Decl.Type, SP->Decl.IdList);
                }
            }
            return;
        try_rule_2:;
        }
        {
            GenSetListScope(SP->Decl.IdList);
        }
        return;
    }
    if (Tree_IsType(SP, kAVal)) {
        {
            if (!((IsZeroSizeType(ExprType(SP->AVal.Expr)))))
                goto try_rule_4;
            {
                GenSetScope(SP->AVal.Sym);
                CodeSym(SP->AVal.Sym);
                WriteText(" = NULL;");
                NewLine();
            }
        }
        return;
    try_rule_4:;
    }

    switch (SP->Kind) {
    case kIs: {
        if (!((IsZeroSizeType(ExprType(SP->Is.Elemental)))))
            goto try_rule_5;
        {
            GenSetScope(SP->Is.Sym);
            CodeSym(SP->Is.Sym);
            WriteText(" = NULL;");
            NewLine();
        }
    }
        return;
    try_rule_5:;

        {
            if (!((IsTimerType(SymbolType(SP->Is.Sym)))))
                goto try_rule_26;
        }
        return;
    try_rule_26:;

        if (Tree_IsType(SP->Is.Type, kUserStructTypes)) {
            if (Tree_IsType(SP->Is.Elemental, kTable)) {
                {
                    GenSetScope(SP->Is.Sym);
                    GenInitUserType(SP->Is.Sym, SP->Is.Type->UserStructTypes.FieldList,
                                    SP->Is.Elemental->Table.ExprList);
                }
                return;
            }
        }
        if (Tree_IsType(SP->Is.Elemental, kTable)) {
            {
                GenSetScope(SP->Is.Sym);
                GenInitTable(SP->Is.Sym, 0, SP->Is.Elemental->Table.ExprList);
            }
            return;
        }
        if (Tree_IsType(SP->Is.Elemental, kElement)) {
            {
                if (!((IsScalarType(SymbolType(SP->Is.Sym)))))
                    goto try_rule_29;
                {
                    if (!((IsChanType(SymbolType(SP->Is.Sym)))))
                        goto try_rule_29;
                    {
                        GenSetScope(SP->Is.Sym);
                        CodeSym(SP->Is.Sym);
                        WriteText(" = ");
                        CCodeTypeName(SymbolType(SP->Is.Sym), false);
                        CodeChannelElement(SP->Is.Elemental, false);
                        WriteText(";");
                        NewLine();
                    }
                }
            }
            return;
        try_rule_29:;

            {
                if (!((IsChanType(SymbolType(SP->Is.Sym)))))
                    goto try_rule_30;
                {
                    GenSetScope(SP->Is.Sym);
                    CodeSym(SP->Is.Sym);
                    WriteText(" = ");
                    CCodeTypeName(SymbolType(SP->Is.Sym), true);
                    CodeChannelElement(SP->Is.Elemental, true);
                    WriteText(";");
                    NewLine();
                    GenInitIsArray(SP->Is.Sym, SymbolType(SP->Is.Sym), SP->Is.Elemental,
                                   GetElementSymbol(SP->Is.Elemental),
                                   ElementType(SP->Is.Elemental));
                }
            }
            return;
        try_rule_30:;

            {
                if (!((IsScalarType(SymbolType(SP->Is.Sym)))))
                    goto try_rule_31;
                {
                    GenSetScope(SP->Is.Sym);
                    CodeSym(SP->Is.Sym);
                    WriteText(" = ");
                    CodeElement(SP->Is.Elemental, false);
                    WriteText(";");
                    NewLine();
                }
            }
            return;
        try_rule_31:;

            {
                GenSetScope(SP->Is.Sym);
                CodeSym(SP->Is.Sym);
                WriteText(" = ");
                CCodeTypeName(SymbolType(SP->Is.Sym), true);
                CodeElement(SP->Is.Elemental, true);
                WriteText(";");
                NewLine();
                GenInitIsArray(SP->Is.Sym, SymbolType(SP->Is.Sym), SP->Is.Elemental,
                               GetElementSymbol(SP->Is.Elemental), ElementType(SP->Is.Elemental));
            }
            return;
        }
        break;
    case kRetypes:
    case kReshapes: {
        if (!((IsZeroSizeType(SP->Retypes.Type))))
            goto try_rule_6;
        {
            GenSetScope(SP->Retypes.Sym);
            CodeSym(SP->Retypes.Sym);
            WriteText(" = NULL;");
            NewLine();
        }
    }
        return;
    try_rule_6:;

        if (Tree_IsType(SP->Retypes.Elemental, kElement)) {
            {
                if (!((IsScalarType(SP->Retypes.Type))))
                    goto try_rule_7;
                {
                    if (!((IsChanType(SP->Retypes.Type))))
                        goto try_rule_7;
                    {
                        GenSetScope(SP->Retypes.Sym);
                        CodeSym(SP->Retypes.Sym);
                        WriteText(" = ");
                        CCodeTypeName(SP->Retypes.Type, false);
                        CodeChannelElement(SP->Retypes.Elemental, false);
                        WriteText(";");
                        NewLine();
                    }
                }
            }
            return;
        try_rule_7:;

            {
                if (!((IsChanType(SP->Retypes.Type))))
                    goto try_rule_8;
                {
                    GenSetScope(SP->Retypes.Sym);
                    CodeSym(SP->Retypes.Sym);
                    WriteText(" = ");
                    CCodeTypeName(SP->Retypes.Type, true);
                    CodeChannelElement(SP->Retypes.Elemental, true);
                    WriteText(";");
                    NewLine();
                    GenInitReArray(SP->Retypes.Sym, SP->Retypes.Type, SP->Retypes.Elemental,
                                   GetElementSymbol(SP->Retypes.Elemental),
                                   ElementType(SP->Retypes.Elemental));
                }
            }
            return;
        try_rule_8:;

            {
                if (!((IS_Mode(xxEmulate))))
                    goto try_rule_9;
                {
                    GenEmuRetype(SP->Retypes.Type, SP->Retypes.Sym,
                                 ElementType(SP->Retypes.Elemental), SP->Retypes.Elemental);
                }
            }
            return;
        try_rule_9:;

            {
                if (!((IsScalarType(SP->Retypes.Type))))
                    goto try_rule_10;
                {
                    GenSetScope(SP->Retypes.Sym);
                    CodeSym(SP->Retypes.Sym);
                    WriteText(" = *");
                    CCodeTypeName(SP->Retypes.Type, true);
                    CodeElement(SP->Retypes.Elemental, true);
                    WriteText(";");
                    NewLine();
                }
            }
            return;
        try_rule_10:;

            {
                GenSetScope(SP->Retypes.Sym);
                CodeSym(SP->Retypes.Sym);
                WriteText(" = ");
                CCodeTypeName(SP->Retypes.Type, true);
                CodeElement(SP->Retypes.Elemental, true);
                WriteText(";");
                NewLine();
                GenInitReArray(SP->Retypes.Sym, SP->Retypes.Type, SP->Retypes.Elemental,
                               GetElementSymbol(SP->Retypes.Elemental),
                               ElementType(SP->Retypes.Elemental));
            }
            return;
        }
        break;
    case kValRetypes:
    case kValReshapes: {
        if (!((IS_Mode(xxEmulate))))
            goto try_rule_12;
        {
            if (!((IsScalarType(ExprType(SP->ValRetypes.Expr)))))
                goto try_rule_12;
            {
                if (!((IsConstExpr(SP->ValRetypes.Expr))))
                    goto try_rule_12;
                {
                    WriteText("{");
                    Indent();
                    WriteText("static ");
                    CCodeType(ExprType(SP->ValRetypes.Expr));
                    WriteText(" TMP; TMP = ");
                    CodeExpr(SP->ValRetypes.Expr);
                    WriteText(";");
                    NewLine();
                    GenSetScope(SP->ValRetypes.Sym);
                    WriteText("RETYPE(");
                    WriteInt(RetypeSize(SP->ValRetypes.Type));
                    WriteText("^");
                    WriteInt(RetypeSize(ExprType(SP->ValRetypes.Expr)));
                    WriteText(",");
                    CodeRetypeSize(SP->ValRetypes.Type, SP->ValRetypes.Sym, 1);
                    WriteText(",");
                    CodeSymRef(SymbolKind(SP->ValRetypes.Sym), SP->ValRetypes.Sym, true);
                    WriteText(",");
                    WriteText("&TMP);");
                    NewLine();
                    Outdent();
                    WriteText("}");
                    NewLine();
                }
            }
        }
    }
        return;
    try_rule_12:;

        if (SP->ValRetypes.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(SP->ValRetypes.Expr->ElementalExpr.Elemental, kElement)) {
                {
                    if (!((IS_Mode(xxEmulate))))
                        goto try_rule_13;
                    {
                        GenEmuRetype(SP->ValRetypes.Type, SP->ValRetypes.Sym,
                                     ExprType(SP->ValRetypes.Expr),
                                     SP->ValRetypes.Expr->ElementalExpr.Elemental);
                    }
                }
                return;
            try_rule_13:;
            }
        }
        {
            if (!((IsScalarType(SP->ValRetypes.Type))))
                goto try_rule_14;
            {
                if (!((IsScalarType(ExprType(SP->ValRetypes.Expr)))))
                    goto try_rule_14;
                {
                    GenSetScope(SP->ValRetypes.Sym);
                    WriteText("*(");
                    CCodeTypeName(ExprType(SP->ValRetypes.Expr), true);
                    CodeSymRef(SymbolKind(SP->ValRetypes.Sym), SP->ValRetypes.Sym, true);
                    WriteText(") = ");
                    CodeExpr(SP->ValRetypes.Expr);
                    WriteText(";");
                    NewLine();
                }
            }
        }
        return;
    try_rule_14:;

        {
            if (!((IsScalarType(ExprType(SP->ValRetypes.Expr)))))
                goto try_rule_15;
            {
                if (!((IsConstExpr(SP->ValRetypes.Expr))))
                    goto try_rule_15;
                {
                    WriteText("{");
                    Indent();
                    WriteText("static ");
                    CCodeType(ExprType(SP->ValRetypes.Expr));
                    WriteText(" TMP; TMP = ");
                    CodeExpr(SP->ValRetypes.Expr);
                    WriteText(";");
                    NewLine();
                    GenSetScope(SP->ValRetypes.Sym);
                    CodeSym(SP->ValRetypes.Sym);
                    WriteText(" = ");
                    CCodeTypeName(SP->ValRetypes.Type, true);
                    WriteText("&TMP;");
                    NewLine();
                    Outdent();
                    WriteText("}");
                    NewLine();
                }
            }
        }
        return;
    try_rule_15:;

        if (SP->ValRetypes.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(SP->ValRetypes.Expr->ElementalExpr.Elemental, kElement)) {
                {
                    if (!((IsScalarType(SP->ValRetypes.Type))))
                        goto try_rule_16;
                    {
                        GenSetScope(SP->ValRetypes.Sym);
                        CodeSym(SP->ValRetypes.Sym);
                        WriteText(" = *(");
                        CCodeTypeName(SP->ValRetypes.Type, true);
                        CodeArrayExpr(SP->ValRetypes.Expr, true);
                        WriteText(");");
                        NewLine();
                        GenInitReArray(
                            SP->ValRetypes.Sym, SP->ValRetypes.Type,
                            SP->ValRetypes.Expr->ElementalExpr.Elemental,
                            GetElementSymbol(SP->ValRetypes.Expr->ElementalExpr.Elemental),
                            ExprType(SP->ValRetypes.Expr->ElementalExpr.Elemental));
                    }
                }
                return;
            try_rule_16:;

                {
                    GenSetScope(SP->ValRetypes.Sym);
                    CodeSym(SP->ValRetypes.Sym);
                    WriteText(" = ");
                    CCodeTypeName(SP->ValRetypes.Type, true);
                    CodeArrayExpr(SP->ValRetypes.Expr, true);
                    WriteText(";");
                    NewLine();
                    GenInitReArray(SP->ValRetypes.Sym, SP->ValRetypes.Type,
                                   SP->ValRetypes.Expr->ElementalExpr.Elemental,
                                   GetElementSymbol(SP->ValRetypes.Expr->ElementalExpr.Elemental),
                                   ExprType(SP->ValRetypes.Expr->ElementalExpr.Elemental));
                }
                return;
            }
        }
        break;
    case kVal:
        if (SP->Val.Expr->Kind == kElementalExpr) {
            {
                if (!((IsConstExpr(SP->Val.Expr))))
                    goto try_rule_18;
                {
                    if (!((!IsScalarType(ExprType(SP->Val.Expr)))))
                        goto try_rule_18;
                    {
                        WriteText("{");
                        Indent();
                        WriteText("static ");
                        CCodeType(ExprType(SP->Val.Expr));
                        WriteText(" TMP");
                        CCodeTypeId(ExprType(SP->Val.Expr));
                        WriteText(" = ");
                        CodeConstArray(ExprType(SP->Val.Expr->ElementalExpr.Elemental),
                                       SP->Val.Expr->ElementalExpr.Elemental->Elemental.CA);
                        WriteText(";");
                        NewLine();
                        GenSetScope(SP->Val.Sym);
                        CodeSym(SP->Val.Sym);
                        WriteText(" = (");
                        CCodeType(ExprType(SP->Val.Expr));
                        WriteText("*)TMP;");
                        NewLine();
                        Outdent();
                        WriteText("}");
                        NewLine();
                    }
                }
            }
            return;
        try_rule_18:;
        }
        if (Tree_IsType(SP->Val.Expr, kStringElement)) {
            {
                if (!((IsConstExpr(SP->Val.Expr))))
                    goto try_rule_19;
                {
                    if (!((IsArrayType(ExprType(SP->Val.Expr)))))
                        goto try_rule_19;
                    {
                        WriteText("{");
                        Indent();
                        WriteText("static ");
                        CCodeType(ExprType(SP->Val.Expr));
                        WriteText(" TMP");
                        CCodeTypeId(ExprType(SP->Val.Expr));
                        WriteText(" = ");
                        CodeConstArray(ExprType(SP->Val.Expr), SP->Val.Expr->StringElement.CA);
                        WriteText(";");
                        NewLine();
                        GenSetScope(SP->Val.Sym);
                        CodeSym(SP->Val.Sym);
                        WriteText(" = TMP;");
                        NewLine();
                        Outdent();
                        WriteText("}");
                        NewLine();
                    }
                }
            }
            return;
        try_rule_19:;
        }
        {
            if (!((IsConstExpr(SP->Val.Expr))))
                goto try_rule_20;
            {
                if (!((!IsNewSymbol(SP->Val.Sym))))
                    goto try_rule_20;
            }
        }
        return;
    try_rule_20:;

        if (Tree_IsType(SP->Val.Type, kUserStructTypes)) {
            if (SP->Val.Expr->Kind == kElementalExpr) {
                if (Tree_IsType(SP->Val.Expr->ElementalExpr.Elemental, kTable)) {
                    {
                        GenInitUserType(SP->Val.Sym, SP->Val.Type->UserStructTypes.FieldList,
                                        SP->Val.Expr->ElementalExpr.Elemental->Table.ExprList);
                        GenSetScope(SP->Val.Sym);
                    }
                    return;
                }
            }
        }
        if (SP->Val.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(SP->Val.Expr->ElementalExpr.Elemental, kTable)) {
                {
                    GenInitTable(SP->Val.Sym, 0,
                                 SP->Val.Expr->ElementalExpr.Elemental->Table.ExprList);
                    GenSetScope(SP->Val.Sym);
                }
                return;
            }
        }
        if (SP->Val.Expr->Kind == kFuncCall) {
            {
                if (!((IsSTVFunction(SymbolKind(SP->Val.Expr->FuncCall.Sym)))))
                    goto try_rule_23;
                {
                    GenFuncCall(SymbolKind(SP->Val.Expr->FuncCall.Sym), SP->Val.Expr, SP);
                    WriteText(";");
                    NewLine();
                    GenSetScope(SP->Val.Sym);
                }
            }
            return;
        try_rule_23:;
        }
        {
            if (!((IsScalarType(SymbolType(SP->Val.Sym)))))
                goto try_rule_24;
            {
                GenSetScope(SP->Val.Sym);
                CodeSym(SP->Val.Sym);
                WriteText(" = ");
                CCodeTypeName(SymbolType(SP->Val.Sym), false);
                CodeExpr(SP->Val.Expr);
                WriteText(";");
                NewLine();
            }
        }
        return;
    try_rule_24:;

        if (SP->Val.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(SP->Val.Expr->ElementalExpr.Elemental, kElement)) {
                {
                    GenSetScope(SP->Val.Sym);
                    CodeSym(SP->Val.Sym);
                    WriteText(" = ");
                    CCodeTypeName(SymbolType(SP->Val.Sym), true);
                    CodeArrayExpr(SP->Val.Expr, true);
                    WriteText(";");
                    NewLine();
                    GenInitIsArray(SP->Val.Sym, SymbolType(SP->Val.Sym),
                                   SP->Val.Expr->ElementalExpr.Elemental,
                                   GetElementSymbol(SP->Val.Expr->ElementalExpr.Elemental),
                                   ExprType(SP->Val.Expr));
                }
                return;
            }
        }
        break;
    case kCallFrame:
        return;

    case kParFrame:
        return;

    case kDefAProc:
    case kDefProc:
    case kInlineDefProc:
    case kPrototypeProc:
        return;

    case kDefAFunc:
    case kDefFunc:
    case kInlineDefFunc:
    case kDefIsFunc:
    case kInlineDefIsFunc:
    case kPrototypeFunc:
        return;

    case kDefAPro:
    case kDefSeqPro:
    case kDefTagPro:
        return;

    case kNullSpec:
        return;

    case kDeclType:
        return;
    }

    {
        WNYI(SP, SP->Spec.Pos);
    }
    return;

    ;
}

static void GenInitUserType(tSymbol yyP128, tTree yyP127, tTree yyP126)
{
    if (yyP127->Kind == kAField) {
        if (yyP126->Kind == kAnExpr) {
            {
                if (!((IsScalarType(yyP127->AField.Type))))
                    goto try_rule_1;
                {
                    WriteText("*((");
                    CCodeType(yyP127->AField.Type);
                    WriteText("*)(((BYTE*)");
                    CodeSym(yyP128);
                    WriteText(")+");
                    WriteInt(CalcOffset(SymbolType(yyP128), yyP127));
                    WriteText(")) = ");
                    CodeExpr(yyP126->AnExpr.Expr);
                    WriteText(";");
                    NewLine();
                    GenInitUserType(yyP128, yyP127->AField.Next, yyP126->AnExpr.Next);
                }
            }
            return;
        try_rule_1:;

            {
                WriteStr(ASSIGN);
                WriteText("(");
                WriteText("(((BYTE*)");
                CodeSym(yyP128);
                WriteText(")+");
                WriteInt(CalcOffset(SymbolType(yyP128), yyP127));
                WriteText("),");
                CodeArrayExpr(yyP126->AnExpr.Expr, true);
                WriteText(",");
                GenArrayTypeSize(ExprType(yyP126->AnExpr.Expr));
                WriteText("); ");
                NewLine();
                GenInitUserType(yyP128, yyP127->AField.Next, yyP126->AnExpr.Next);
            }
            return;
        }
    }
    if (yyP126->Kind == kNoExpr) {
        return;
    }
    PassFailed("GenInitUserType");
    ;
}

static void GenInitTable(tSymbol yyP131, int yyP130, tTree yyP129)
{
    if (yyP129->Kind == kAnExpr) {
        {
            if (!((IsScalarType(ExprType(yyP129->AnExpr.Expr)))))
                goto try_rule_1;
            {
                CodeSym(yyP131);
                WriteText("[");
                WriteInt(yyP130);
                WriteText("] = ");
                CodeExpr(yyP129->AnExpr.Expr);
                WriteText(";");
                NewLine();
                GenInitTable(yyP131, yyP130 + 1, yyP129->AnExpr.Next);
            }
        }
        return;
    try_rule_1:;

        {
            WriteStr(ASSIGN);
            WriteText("(");
            CodeSym(yyP131);
            WriteText("[");
            WriteInt(yyP130);
            WriteText("],");
            CodeArrayExpr(yyP129->AnExpr.Expr, true);
            WriteText(",");
            GenArrayTypeSize(ExprType(yyP129->AnExpr.Expr));
            WriteText("); ");
            NewLine();
            GenInitTable(yyP131, yyP130 + 1, yyP129->AnExpr.Next);
        }
        return;
    }
    if (yyP129->Kind == kNoExpr) {
        return;
    }
    PassFailed("GenInitTable");
    ;
}

static void GenArrayTypeSize(tTree yyP132)
{
    if (Tree_IsType(yyP132, kArray)) {
        {
            WriteText("(");
            CodeExpr(yyP132->Array.Expr);
            WriteText("*");
            GenArrayTypeSize(yyP132->Array.Type);
            WriteText(")");
        }
        return;
    }
    {
        if (!((IsChanType(yyP132))))
            goto try_rule_2;
        {
            WriteText("sizeof(");
            CCodeType(yyP132);
            WriteText(" *)");
        }
    }
    return;
try_rule_2:;

    {
        WriteInt(PrimTypeSize(yyP132));
    }
    return;

    ;
}

static void GenEmuRetype(tTree yyP136, tSymbol yyP135, tTree yyP134, tTree yyP133)
{
    {
        if (!((RetypeSize(yyP136) == RetypeSize(yyP134))))
            goto try_rule_1;
        {
            if (!((!IsScalarType(yyP136))))
                goto try_rule_1;
            {
                CodeSym(yyP135);
                WriteText(" = ");
                CCodeTypeName(yyP136, true);
                CodeElement(yyP133, true);
                WriteText(";");
                NewLine();
                GenInitReArray(yyP135, SymbolType(yyP135), yyP133, GetElementSymbol(yyP133),
                               yyP134);
            }
        }
    }
    return;
try_rule_1:;

    {
        if (!((!IsBoundedType(yyP136))))
            goto try_rule_2;
        {
            GenInitReArray(yyP135, SymbolType(yyP135), yyP133, GetElementSymbol(yyP133), yyP134);
            WriteText("ALLOCRETYPE(");
            CodeSym(yyP135);
            WriteText(",");
            CCodeType(yyP136);
            WriteText("*,");
            CodeRetypeSize(yyP136, yyP135, 1);
            WriteText(");");
            NewLine();
            if (!((false)))
                goto try_rule_2;
        }
    }
    return;
try_rule_2:;

    {
        GenSetScope(yyP135);
        WriteText("RETYPE(");
        WriteInt(RetypeSize(yyP136));
        WriteText("^");
        WriteInt(RetypeSize(yyP134));
        WriteText(",");
        CodeRetypeSize(yyP136, yyP135, 1);
        WriteText(",");
        CodeSymRef(SymbolKind(yyP135), yyP135, true);
        WriteText(",");
        CodeElement(yyP133, true);
        WriteText(");");
        NewLine();
    }
    return;

    ;
}

static void CodeRetypeSize(tTree yyP139, tSymbol yyP138, int yyP137)
{
    if (Tree_IsType(yyP139, kArray)) {
        if (yyP139->Array.Expr->Kind == kUnBound) {
            {
                CodeSym(yyP138);
                WriteText("_Dim");
                WriteInt(TypeDepth(yyP139));
                WriteText("*");
                CodeRetypeSize(yyP139->Array.Type, yyP138, yyP137);
            }
            return;
        }
        {
            CodeRetypeSize(yyP139->Array.Type, yyP138, yyP137 * ValConstInt(yyP139->Array.Expr));
        }
        return;
    }
    {
        WriteInt(yyP137 * PrimTypeSize(yyP139));
    }
    return;

    ;
}

static int RetypeSize(tTree yyP140)
{
    if (Tree_IsType(yyP140, kArray)) {
        return RetypeSize(yyP140->Array.Type);
    }
    return PrimTypeSize(yyP140) - 1;
}

static void GenInitChanList(tTree yyP141)
{
    if (yyP141->Kind == kAnId) {
        {
            CodeSym(yyP141->AnId.Sym);
            WriteText(" = &");
            CodeSym(yyP141->AnId.Sym);
            WriteText("_CHAN");
            WriteText(";");
            NewLine();
            WriteText("INITCH(");
            CodeSym(yyP141->AnId.Sym);
            WriteText(");");
            NewLine();
            GenInitChanList(yyP141->AnId.Next);
        }
        return;
    }
    if (yyP141->Kind == kNoId) {
        return;
    }
    PassFailed("GenInitChanList");
    ;
}

static void GenInitChanSubs(int yyP143, int yyP142)
{
    {
        if (!((yyP143 < yyP142)))
            goto try_rule_1;
        {
            WriteText("[TMP");
            WriteInt(yyP143);
            WriteText("]");
            GenInitChanSubs(yyP143 + 1, yyP142);
        }
    }
    return;
try_rule_1:;

    return;

    ;
}

static void GenInitChanArray(tTree yyP146, tSymbol yyP145, int yyP144)
{
    if (Tree_IsType(yyP146, kArray)) {
        {
            WriteText("{");
            Indent();
            NewLine();
            WriteText("int TMP");
            WriteInt(yyP144);
            WriteText(";");
            NewLine();
            WriteText("for (TMP");
            WriteInt(yyP144);
            WriteText("=0;TMP");
            WriteInt(yyP144);
            WriteText("<");
            CodeExpr(yyP146->Array.Expr);
            WriteText(";TMP");
            WriteInt(yyP144);
            WriteText("++)");
            NewLine();
            WriteText("{");
            Indent();
            NewLine();
            GenInitChanArray(yyP146->Array.Type, yyP145, yyP144 + 1);
            Outdent();
            WriteText("}");
            NewLine();
            Outdent();
            WriteText("}");
            NewLine();
        }
        return;
    }
    if (yyP146->Kind == kChan) {
        {
            CodeSym(yyP145);
            GenInitChanSubs(0, yyP144);
            WriteText(" = &");
            CodeSym(yyP145);
            WriteText("_CHAN");
            GenInitChanSubs(0, yyP144);
            WriteText(";");
            NewLine();
            WriteText("INITCH(");
            CodeSym(yyP145);
            GenInitChanSubs(0, yyP144);
            WriteText(");");
            NewLine();
        }
        return;
    }
    PassFailed("GenInitChanArray");
    ;
}

static void GenInitChanArrayList(tTree yyP148, tTree yyP147)
{
    if (yyP147->Kind == kAnId) {
        {
            GenInitChanArray(yyP148, yyP147->AnId.Sym, 0);
            GenInitChanArrayList(yyP148, yyP147->AnId.Next);
        }
        return;
    }
    if (yyP147->Kind == kNoId) {
        return;
    }
    PassFailed("GenInitChanArrayList");
    ;
}

static void GenInitIsArray(tSymbol yyP153, tTree yyP152, tTree yyP151, tSymbol yyP150, tTree yyP149)
{
    if (Tree_IsType(yyP152, kArray)) {
        if (yyP151->Kind == kRange) {
            if (Tree_IsType(yyP149, kArray)) {
                {
                    if (!((!IsConstExpr(yyP152->Array.Expr))))
                        goto try_rule_1;
                    {
                        GenInitIsArray(yyP153, yyP152->Array.Type, yyP151->Range.Next, yyP150,
                                       yyP149->Array.Type);
                        CodeSym(yyP153);
                        WriteStr(DIM);
                        WriteInt(TypeDepth(yyP152));
                        WriteText(" = ");
                        CodeExpr(yyP151->Range.For);
                        WriteText(";");
                        NewLine();
                    }
                }
                return;
            try_rule_1:;

                {
                    GenInitIsArray(yyP153, yyP152->Array.Type, yyP151->Range.Next, yyP150,
                                   yyP149->Array.Type);
                    WriteStr(CHK);
                    WriteText("(");
                    CodeExpr(yyP152->Array.Expr);
                    WriteText(" == ");
                    CodeExpr(yyP151->Range.For);
                    WriteText(",");
                    WriteStr(MSG_AIM);
                    WriteText(");");
                    NewLine();
                }
                return;
            }
        }
        if (Tree_IsType(yyP149, kArray)) {
            {
                if (!((!IsConstExpr(yyP152->Array.Expr))))
                    goto try_rule_3;
                {
                    GenInitIsArray(yyP153, yyP152->Array.Type, yyP151, yyP150, yyP149->Array.Type);
                    CodeSym(yyP153);
                    WriteStr(DIM);
                    WriteInt(TypeDepth(yyP152));
                    WriteText(" = ");
                    CodeSizeOp(yyP151, yyP149);
                    WriteText("; ");
                    NewLine();
                }
            }
            return;
        try_rule_3:;

            {
                if (!((!IsConstExpr(yyP149->Array.Expr))))
                    goto try_rule_4;
                {
                    GenInitIsArray(yyP153, yyP152->Array.Type, yyP151, yyP150, yyP149->Array.Type);
                    WriteStr(CHK);
                    WriteText("(");
                    CodeExpr(yyP152->Array.Expr);
                    WriteText(" == ");
                    CodeSym(yyP150);
                    WriteStr(DIM);
                    WriteInt(TypeDepth(yyP149));
                    WriteText(",");
                    WriteStr(MSG_AIM);
                    WriteText(");");
                    NewLine();
                }
            }
            return;
        try_rule_4:;

            {
                GenInitIsArray(yyP153, yyP152->Array.Type, yyP151, yyP150, yyP149->Array.Type);
            }
            return;
        }
    }
    return;

    ;
}

static void GenInitReArray(tSymbol yyP158, tTree yyP157, tTree yyP156, tSymbol yyP155, tTree yyP154)
{
    if (Tree_IsType(yyP154, kArray)) {
        {
            if (!((CheckValidDeclType(yyP157))))
                goto try_rule_1;
            {
                if (!((CheckValidDeclType(yyP154))))
                    goto try_rule_1;
            }
        }
        return;
    try_rule_1:;
    }
    {
        GenInitMissingDimensions(yyP158, yyP157, yyP156, yyP154);
        WriteStr(CHK);
        WriteText("(");
        GenArraySize(yyP158, yyP157);
        WriteText(" == ");
        GenElementSize(yyP156, yyP154);
        WriteText(",");
        WriteStr(MSG_ARM);
        WriteText(");");
        NewLine();
    }
    return;

    ;
}

static void GenInitMissingDimensions(tSymbol yyP162, tTree yyP161, tTree yyP160, tTree yyP159)
{
    if (Tree_IsType(yyP161, kArray)) {
        if (yyP161->Array.Expr->Kind == kUnBound) {
            {
                CodeSym(yyP162);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP161));
                WriteText(" = ");
                WriteText("((");
                GenElementSize(yyP160, yyP159);
                WriteText(")/(");
                GenArrayUnBoundSize(SymbolType(yyP162));
                WriteText(")) ;");
                NewLine();
                GenInitMissingDimensions(yyP162, yyP161->Array.Type, yyP160, yyP159);
            }
            return;
        }
        {
            if (!((!IsConstExpr(yyP161->Array.Expr))))
                goto try_rule_2;
            {
                CodeSym(yyP162);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP161));
                WriteText(" = ");
                CodeExpr(yyP161->Array.Expr);
                WriteText(";");
                NewLine();
                GenInitMissingDimensions(yyP162, yyP161->Array.Type, yyP160, yyP159);
            }
        }
        return;
    try_rule_2:;

        {
            GenInitMissingDimensions(yyP162, yyP161->Array.Type, yyP160, yyP159);
        }
        return;
    }
    return;

    ;
}

static void GenArrayUnBoundSize(tTree yyP163)
{
    if (Tree_IsType(yyP163, kArray)) {
        if (yyP163->Array.Expr->Kind == kUnBound) {
            {
                GenArrayUnBoundSize(yyP163->Array.Type);
            }
            return;
        }
        {
            CodeExpr(yyP163->Array.Expr);
            WriteText(" * ");
            GenArrayUnBoundSize(yyP163->Array.Type);
        }
        return;
    }
    if (Tree_IsType(yyP163, kUserStructTypes)) {
        {
            WriteInt(CalcTypeSize(yyP163));
        }
        return;
    }
    {
        if (!((IsChanType(yyP163))))
            goto try_rule_4;
        {
            WriteText("sizeof(");
            CCodeType(yyP163);
            WriteText(" *)");
        }
    }
    return;
try_rule_4:;

    {
        WriteText("sizeof(");
        CCodeType(yyP163);
        WriteText(")");
    }
    return;

    ;
}

static void GenResults(tTree yyP164)
{
    if (yyP164->Kind == kASpec) {
        {
            GenResults(yyP164->ASpec.Next);
            GenResult(yyP164->ASpec.Spec);
        }
        return;
    }
    if (yyP164->Kind == kNoSpec) {
        return;
    }
    PassFailed("GenResults");
    ;
}

static void GenResult(tTree yyP165)
{
    if (yyP165->Kind == kIs) {
        {
            if (!((IsChanOrTimerType(SymbolType(yyP165->Is.Sym)))))
                goto try_rule_1;
        }
        return;
    try_rule_1:;

        if (Tree_IsType(yyP165->Is.Elemental, kTable)) {
            {
                GenResultTable(yyP165->Is.Sym, 0, yyP165->Is.Elemental->Table.ExprList);
            }
            return;
        }
        if (Tree_IsType(yyP165->Is.Elemental, kElement)) {
            {
                if (!((IsScalarType(SymbolType(yyP165->Is.Sym)))))
                    goto try_rule_4;
                {
                    CodeElement(yyP165->Is.Elemental, false);
                    WriteText(" = ");
                    CodeSym(yyP165->Is.Sym);
                    WriteText(";");
                    NewLine();
                }
            }
            return;
        try_rule_4:;
        }
    }
    if (Tree_IsType(yyP165, kRetypes)) {
        {
            if (!((IsChanOrTimerType(SymbolType(yyP165->Retypes.Sym)))))
                goto try_rule_2;
        }
        return;
    try_rule_2:;

        {
            if (!((IS_Mode(xxEmulate))))
                goto try_rule_6;
            {
                GenEmuRetypeResult(yyP165->Retypes.Type, yyP165->Retypes.Sym,
                                   ElementType(yyP165->Retypes.Elemental),
                                   yyP165->Retypes.Elemental);
            }
        }
        return;
    try_rule_6:;

        if (Tree_IsType(yyP165->Retypes.Elemental, kElement)) {
            {
                if (!((IsScalarType(yyP165->Retypes.Type))))
                    goto try_rule_7;
                {
                    WriteText("*");
                    CCodeTypeName(yyP165->Retypes.Type, true);
                    CodeElement(yyP165->Retypes.Elemental, true);
                    WriteText(" = ");
                    CodeSym(yyP165->Retypes.Sym);
                    WriteText(";");
                    NewLine();
                }
            }
            return;
        try_rule_7:;
        }
    }
    if (Tree_IsType(yyP165, kValRetypes)) {
        if (yyP165->ValRetypes.Expr->Kind == kElementalExpr) {
            {
                if (!((IS_Mode(xxEmulate))))
                    goto try_rule_5;
                {
                    if (!((RetypeSize(yyP165->ValRetypes.Type) !=
                           RetypeSize(
                               ElementType(yyP165->ValRetypes.Expr->ElementalExpr.Elemental)))))
                        goto try_rule_5;
                    {
                        if (!((!IsBoundedType(yyP165->ValRetypes.Type))))
                            goto try_rule_5;
                        {
                            if (!((!IsScalarType(yyP165->ValRetypes.Type))))
                                goto try_rule_5;
                            {
                                WriteText("FREERETYPE(");
                                CodeSym(yyP165->ValRetypes.Sym);
                                WriteText(");");
                                NewLine();
                            }
                        }
                    }
                }
            }
            return;
        try_rule_5:;
        }
    }
    return;

    ;
}

static void GenResultTable(tSymbol yyP168, int yyP167, tTree yyP166)
{
    if (yyP166->Kind == kAnExpr) {
        {
            if (!((IsScalarType(ExprType(yyP166->AnExpr.Expr)))))
                goto try_rule_1;
            {
                CodeExpr(yyP166->AnExpr.Expr);
                WriteText(" = ");
                CodeSym(yyP168);
                WriteText("[");
                WriteInt(yyP167);
                WriteText("];");
                NewLine();
                GenResultTable(yyP168, yyP167 + 1, yyP166->AnExpr.Next);
            }
        }
        return;
    try_rule_1:;

        {
            WriteStr(ASSIGN);
            WriteText("(");
            CodeArrayExpr(yyP166->AnExpr.Expr, true);
            WriteText(",");
            CodeSym(yyP168);
            WriteText("[");
            WriteInt(yyP167);
            WriteText("],");
            GenArrayTypeSize(ExprType(yyP166->AnExpr.Expr));
            WriteText("); ");
            NewLine();
            GenResultTable(yyP168, yyP167 + 1, yyP166->AnExpr.Next);
        }
        return;
    }
    PassFailed("GenResultTable");
    ;
}

static void GenEmuRetypeResult(tTree yyP172, tSymbol yyP171, tTree yyP170, tTree yyP169)
{
    {
        if (!((RetypeSize(yyP172) == RetypeSize(yyP170))))
            goto try_rule_1;
    }
    return;
try_rule_1:;

    if (Tree_IsType(yyP169, kElement)) {
        {
            GenSetScope(yyP171);
            WriteText("RETYPE(");
            WriteInt(RetypeSize(yyP172));
            WriteText("^");
            WriteInt(RetypeSize(yyP170));
            WriteText(",");
            CodeRetypeSize(yyP172, yyP171, 1);
            WriteText(",");
            CodeElement(yyP169, true);
            WriteText(",");
            CodeSymRef(SymbolKind(yyP171), yyP171, true);
            WriteText(");");
            NewLine();
            if (!((false)))
                goto try_rule_2;
        }
        return;
    try_rule_2:;

        {
            if (!((RetypeSize(yyP172) != RetypeSize(ElementType(yyP169)))))
                goto try_rule_3;
            {
                if (!((!IsBoundedType(yyP172))))
                    goto try_rule_3;
                {
                    if (!((!IsScalarType(yyP172))))
                        goto try_rule_3;
                    {
                        WriteText("FREERETYPE(");
                        CodeSym(yyP171);
                        WriteText(");");
                        NewLine();
                    }
                }
            }
        }
        return;
    try_rule_3:;

        return;
    }
    PassFailed("GenEmuRetypeResult");
    ;
}

static int GenRepStart(tTree yyP173)
{
    int lab;
    {
        if (!((IsConstInt(yyP173->Replicator.From))))
            goto try_rule_1;
        {
            if (!((IsConstInt(yyP173->Replicator.For))))
                goto try_rule_1;
            {
                lab = NewLabel();
                GenSetScope(yyP173->Replicator.Sym);
                CodeSymRef(Symbol(yyP173->Replicator.Sym).Kind, yyP173->Replicator.Sym, false);
                WriteText(" = ");
                CodeExpr(yyP173->Replicator.From);
                WriteText(";");
                NewLine();
                WriteText("GOTO(");
                WriteLabelValue(lab);
                WriteText(");");
                NewLine();
            }
        }
    }
    return lab;
try_rule_1:;

    {
        lab = NewLabel();
        GenSetScope(yyP173->Replicator.Sym);
        CodeSymRef(Symbol(yyP173->Replicator.Sym).Kind, yyP173->Replicator.Sym, false);
        WriteText(" = ");
        CodeExpr(yyP173->Replicator.From);
        WriteText(";");
        NewLine();
        CodeSymRef(Symbol(yyP173->Replicator.Sym).Kind, yyP173->Replicator.Sym, false);
        WriteText("_End = ");
        CodeSymRef(Symbol(yyP173->Replicator.Sym).Kind, yyP173->Replicator.Sym, false);
        WriteText(" + ");
        CodeExpr(yyP173->Replicator.For);
        WriteText(";");
        NewLine();
        WriteText("GOTO(");
        WriteLabelValue(lab);
        WriteText(");");
        NewLine();
    }
    return lab;
}

static void GenRepEnd(tTree yyP176, int yyP175, int yyP174)
{
    {
        if (!((IsConstInt(yyP176->Replicator.From))))
            goto try_rule_1;
        {
            if (!((IsConstInt(yyP176->Replicator.For))))
                goto try_rule_1;
            {
                CodeSymRef(Symbol(yyP176->Replicator.Sym).Kind, yyP176->Replicator.Sym, false);
                WriteText("++;");
                NewLine();
                WriteLabel(yyP174);
                WriteText("if (");
                CodeSymRef(Symbol(yyP176->Replicator.Sym).Kind, yyP176->Replicator.Sym, false);
                WriteText(" != (");
                CodeExpr(yyP176->Replicator.From);
                WriteText("+");
                CodeExpr(yyP176->Replicator.For);
                WriteText(")) GOTO(");
                WriteLabelValue(yyP175);
                WriteText(");");
                NewLine();
            }
        }
    }
    return;
try_rule_1:;

    {
        CodeSymRef(Symbol(yyP176->Replicator.Sym).Kind, yyP176->Replicator.Sym, false);
        WriteText("++;");
        NewLine();
        WriteLabel(yyP174);
        WriteText("if (");
        CodeSymRef(Symbol(yyP176->Replicator.Sym).Kind, yyP176->Replicator.Sym, false);
        WriteText(" != ");
        CodeSymRef(Symbol(yyP176->Replicator.Sym).Kind, yyP176->Replicator.Sym, false);
        WriteText("_End) GOTO(");
        WriteLabelValue(yyP175);
        WriteText(");");
        NewLine();
    }
    return;

    ;
}

static void GenAltIndex(tTree yyP177)
{
    {
        CodeSymRef(Symbol(yyP177->Replicator.Sym).Kind, yyP177->Replicator.Sym, false);
    }
    return;

    ;
}

static void GenAltSelect(tTree yyP178)
{
    {
        CodeSymRef(Symbol(yyP178->Replicator.Sym).Kind, yyP178->Replicator.Sym, false);
        WriteText("_Alt");
    }
    return;

    ;
}

static void GenForLoop(tTree yyP179)
{
    {
        if (!((IsConstInt(yyP179->Replicator.From))))
            goto try_rule_1;
        {
            if (!((IsConstInt(yyP179->Replicator.For))))
                goto try_rule_1;
            {
                GenSetScope(yyP179->Replicator.Sym);
                WriteText("for (");
                CodeSymRef(Symbol(yyP179->Replicator.Sym).Kind, yyP179->Replicator.Sym, false);
                WriteText(" = ");
                CodeExpr(yyP179->Replicator.From);
                WriteText("; ");
                CodeSymRef(Symbol(yyP179->Replicator.Sym).Kind, yyP179->Replicator.Sym, false);
                WriteText(" != ");
                CodeExpr(yyP179->Replicator.From);
                WriteText(" + ");
                CodeExpr(yyP179->Replicator.For);
                WriteText("; ");
                CodeSymRef(Symbol(yyP179->Replicator.Sym).Kind, yyP179->Replicator.Sym, false);
                WriteText("++)");
                NewLine();
            }
        }
    }
    return;
try_rule_1:;

    {
        GenSetScope(yyP179->Replicator.Sym);
        CodeSymRef(Symbol(yyP179->Replicator.Sym).Kind, yyP179->Replicator.Sym, false);
        WriteText(" = ");
        CodeExpr(yyP179->Replicator.From);
        WriteText(";");
        CodeSymRef(Symbol(yyP179->Replicator.Sym).Kind, yyP179->Replicator.Sym, false);
        WriteText("_End = ");
        CodeSymRef(Symbol(yyP179->Replicator.Sym).Kind, yyP179->Replicator.Sym, false);
        WriteText(" + ");
        CodeExpr(yyP179->Replicator.For);
        WriteText(";");
        NewLine();
        WriteText("for (; ");
        CodeSymRef(Symbol(yyP179->Replicator.Sym).Kind, yyP179->Replicator.Sym, false);
        WriteText(" != ");
        CodeSymRef(Symbol(yyP179->Replicator.Sym).Kind, yyP179->Replicator.Sym, false);
        WriteText("_End; ");
        CodeSymRef(Symbol(yyP179->Replicator.Sym).Kind, yyP179->Replicator.Sym, false);
        WriteText("++)");
        NewLine();
    }
    return;

    ;
}

static void GenForCheck(tTree yyP180)
{
    {
        if (!((IsConstInt(yyP180->Replicator.From))))
            goto try_rule_1;
        {
            if (!((IsConstInt(yyP180->Replicator.For))))
                goto try_rule_1;
            {
                WriteText("if (");
                CodeSymRef(Symbol(yyP180->Replicator.Sym).Kind, yyP180->Replicator.Sym, false);
                WriteText(" == (");
                CodeExpr(yyP180->Replicator.From);
                WriteText(" + ");
                CodeExpr(yyP180->Replicator.For);
                WriteText("))");
                NewLine();
            }
        }
    }
    return;
try_rule_1:;

    {
        WriteText("if (");
        CodeSymRef(Symbol(yyP180->Replicator.Sym).Kind, yyP180->Replicator.Sym, false);
        WriteText(" == ");
        CodeSymRef(Symbol(yyP180->Replicator.Sym).Kind, yyP180->Replicator.Sym, false);
        WriteText("_End) ");
        NewLine();
    }
    return;

    ;
}

static void CodeArrayExpr(tTree yyP182, bool yyP181)
{
    if (yyP182->Kind == kElementalExpr) {
        if (Tree_IsType(yyP182->ElementalExpr.Elemental, kElement)) {
            {
                if (!((IsChanType(ElementType(yyP182->ElementalExpr.Elemental)))))
                    goto try_rule_1;
                {
                    CodeChannelElement(yyP182->ElementalExpr.Elemental, yyP181);
                }
            }
            return;
        try_rule_1:;

            {
                CodeElement(yyP182->ElementalExpr.Elemental, yyP181);
            }
            return;
        }
        if (Tree_IsType(yyP182->ElementalExpr.Elemental, kTableElement)) {
            {
                Message("Unexpected table element", xxError,
                        yyP182->ElementalExpr.Elemental->TableElement.Pos);
            }
            return;
        }
    }
    if (Tree_IsType(yyP182, kStringElement)) {
        {
            Message("Unexpected string element", xxError, yyP182->StringElement.Pos);
        }
        return;
    }
    PassFailed("CodeArrayExpr");
    ;
}

static void CodeExpr(tTree yyP183)
{
    {
        if (!((IsConstExpr(yyP183))))
            goto try_rule_1;
        {
            if (!((IsScalarType(ExprType(yyP183)))))
                goto try_rule_1;
            {
                CodeConstExpr(ExprType(yyP183), ValConstExpr(yyP183));
            }
        }
    }
    return;
try_rule_1:;

    switch (yyP183->Kind) {
    case kBinary:
        if (yyP183->Binary.Op->Kind == kLeftShift) {
            {
                WriteText("LOGSHIFTLEFT(");
                CCodeType(ExprType(yyP183->Binary.Lop));
                WriteText(",");
                CodeExpr(yyP183->Binary.Lop);
                WriteText(",");
                CodeExpr(yyP183->Binary.Rop);
                WriteText(")");
            }
            return;
        }
        if (yyP183->Binary.Op->Kind == kRightShift) {
            {
                WriteText("LOGSHIFTRIGHT(");
                CCodeType(ExprType(yyP183->Binary.Lop));
                WriteText(",");
                CodeExpr(yyP183->Binary.Lop);
                WriteText(",");
                CodeExpr(yyP183->Binary.Rop);
                WriteText(")");
            }
            return;
        }
        if (yyP183->Binary.Op->Kind == kAfterOp) {
            {
                WriteText("AFTER(");
                CodeExpr(yyP183->Binary.Lop);
                WriteText(",");
                CodeExpr(yyP183->Binary.Rop);
                WriteText(")");
            }
            return;
        }
        if (yyP183->Binary.Op->Kind == kRem) {
            {
                if (!((Tree_IsType(ExprType(yyP183), kReal))))
                    goto try_rule_5;
                {
                    WriteText("( remainder((");
                    CodeExpr(yyP183->Binary.Lop);
                    WriteText("),(");
                    CodeExpr(yyP183->Binary.Rop);
                    WriteText(")))");
                }
            }
            return;
        try_rule_5:;
        }
        {
            WriteText("(");
            CodeExpr(yyP183->Binary.Lop);
            CodeOp(yyP183->Binary.Op);
            CodeExpr(yyP183->Binary.Rop);
            WriteText(")");
        }
        return;

    case kUnary:
        if (yyP183->Unary.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(yyP183->Unary.Expr->ElementalExpr.Elemental, kElement)) {
                if (yyP183->Unary.Op->Kind == kSize) {
                    {
                        WriteText("(");
                        CodeSizeOp(yyP183->Unary.Expr->ElementalExpr.Elemental,
                                   ExprType(yyP183->Unary.Expr));
                        WriteText(")");
                    }
                    return;
                }
            }
        }
        {
            WriteText("(");
            CodeOp(yyP183->Unary.Op);
            CodeExpr(yyP183->Unary.Expr);
            WriteText(")");
        }
        return;

    case kBytesInType: {
        GenArraySize(NoSymbol, yyP183->BytesInType.Type);
    }
        return;

    case kBytesInExpr:
        if (yyP183->BytesInExpr.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(yyP183->BytesInExpr.Expr->ElementalExpr.Elemental, kElement)) {
                {
                    GenElementSize(yyP183->BytesInExpr.Expr->ElementalExpr.Elemental,
                                   ElementType(yyP183->BytesInExpr.Expr->ElementalExpr.Elemental));
                }
                return;
            }
        }
        break;
    case kElementalExpr:
        if (Tree_IsType(yyP183->ElementalExpr.Elemental, kElement)) {
            {
                if (!((IsChanType(ElementType(yyP183->ElementalExpr.Elemental)))))
                    goto try_rule_11;
                {
                    if (!((IsScalarType(ElementType(yyP183->ElementalExpr.Elemental)))))
                        goto try_rule_11;
                    {
                        CodeChannelElement(yyP183->ElementalExpr.Elemental, false);
                    }
                }
            }
            return;
        try_rule_11:;

            {
                if (!((IsChanType(ElementType(yyP183->ElementalExpr.Elemental)))))
                    goto try_rule_12;
                {
                    CodeChannelElement(yyP183->ElementalExpr.Elemental, true);
                }
            }
            return;
        try_rule_12:;

            {
                CodeElement(yyP183->ElementalExpr.Elemental, false);
            }
            return;
        }
        break;
    case kConvert: {
        CCodeType(yyP183->Convert.Type);
        CCodeType(ExprType(yyP183->Convert.Expr));
        WriteText("(");
        CodeExpr(yyP183->Convert.Expr);
        WriteText(")");
    }
        return;

    case kRound: {
        CCodeType(yyP183->Round.Type);
        CCodeType(ExprType(yyP183->Round.Expr));
        WriteText("ROUND(");
        CodeExpr(yyP183->Round.Expr);
        WriteText(")");
    }
        return;

    case kTrunc: {
        CCodeType(yyP183->Trunc.Type);
        CCodeType(ExprType(yyP183->Trunc.Expr));
        WriteText("TRUNC(");
        CodeExpr(yyP183->Trunc.Expr);
        WriteText(")");
    }
        return;

    case kMostPos: {
        WriteText("MOSTPOS");
        CCodeType(yyP183->MostPos.Type);
    }
        return;

    case kMostNeg: {
        WriteText("MOSTNEG");
        CCodeType(yyP183->MostNeg.Type);
    }
        return;

    case kFuncCall: {
        GenFuncCall(SymbolKind(yyP183->FuncCall.Sym), yyP183, NoTree);
    }
        return;
    }

    {
        WNYI(yyP183, yyP183->Expr.Pos);
    }
    return;

    ;
}

static void CodeSizeOp(tTree yyP185, tTree yyP184)
{
    if (yyP185->Kind == kRange) {
        if (Tree_IsType(yyP184, kArray)) {
            {
                if (!((!IsConstExpr(yyP184->Array.Expr))))
                    goto try_rule_1;
                {
                    CodeExpr(yyP185->Range.For);
                }
            }
            return;
        try_rule_1:;
        }
    }
    if (Tree_IsType(yyP184, kArray)) {
        {
            if (!((!IsConstExpr(yyP184->Array.Expr))))
                goto try_rule_2;
            {
                CodeSym(GetElementSymbol(yyP185));
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP184));
            }
        }
        return;
    try_rule_2:;

        {
            CodeExpr(yyP184->Array.Expr);
        }
        return;
    }
    PassFailed("CodeSizeOp");
    ;
}

static void CodeConstExpr(tTree yyP187, tValue yyP186)
{
    if (Tree_IsType(yyP187, kInt64)) {
        {
            WritetInt(yyP186.Number, true);
        }
        return;
    }
    if (Tree_IsType(yyP187, kInteger)) {
        {
            WritetInt(yyP186.Number, false);
        }
        return;
    }
    if (Tree_IsType(yyP187, kByte)) {
        {
            WriteInt((unsigned char)yyP186.Number);
        }
        return;
    }
    if (Tree_IsType(yyP187, kBool)) {
        {
            if (!((yyP186.Number)))
                goto try_rule_4;
            {
                WriteText("true");
            }
        }
        return;
    try_rule_4:;

        {
            WriteText("false");
        }
        return;
    }
    if (Tree_IsType(yyP187, kReal32)) {
        {
            WriteReal(yyP186);
        }
        return;
    }
    if (Tree_IsType(yyP187, kReal64)) {
        {
            WriteReal(yyP186);
        }
        return;
    }
    {
        WNYI(yyP187, NoPosition);
    }
    return;

    ;
}

static void CodeAssign(tTree yyP189, tTree yyP188)
{
    if (yyP189->Kind == kNoExpr) {
        if (yyP188->Kind == kNoExpr) {
            return;
        }
    }
    if (yyP189->Kind == kAnExpr) {
        if (yyP189->AnExpr.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(yyP189->AnExpr.Expr->ElementalExpr.Elemental, kTableElement)) {
                {
                    Message("Unexpected table elements on LHS of assign", xxError,
                            yyP189->AnExpr.Expr->ElementalExpr.Pos);
                }
                return;
            }
        }
        if (yyP188->Kind == kAnExpr) {
            if (yyP188->AnExpr.Next->Kind == kAnExpr) {
                if (yyP188->AnExpr.Expr->Kind == kFuncCall) {
                    {
                        if (!((IsMVFunction(SymbolKind(yyP188->AnExpr.Expr->FuncCall.Sym)))))
                            goto try_rule_3;
                        {
                            OpenBlock(false);
                            DoBlock();
                            CodeMVFTemps(yyP189, 0);
                            GenFuncCall(SymbolKind(yyP188->AnExpr.Expr->FuncCall.Sym),
                                        yyP188->AnExpr.Expr, yyP189);
                            WriteText(";");
                            NewLine();
                            CodeMVFTempCopies(yyP189, 0);
                            CloseBlock();
                            CodeAssign(yyP189->AnExpr.Next, yyP188->AnExpr.Next);
                        }
                    }
                    return;
                try_rule_3:;
                }
            }
            if (yyP188->AnExpr.Expr->Kind == kFuncCall) {
                {
                    if (!((IsMVFunction(SymbolKind(yyP188->AnExpr.Expr->FuncCall.Sym)))))
                        goto try_rule_4;
                    {
                        OpenBlock(false);
                        DoBlock();
                        CodeMVFTemps(yyP189, 0);
                        GenFuncCall(SymbolKind(yyP188->AnExpr.Expr->FuncCall.Sym),
                                    yyP188->AnExpr.Expr, yyP189);
                        WriteText(";");
                        NewLine();
                        CodeMVFTempCopies(yyP189, 0);
                        CloseBlock();
                    }
                }
                return;
            try_rule_4:;
            }
        }
    }
    {
        CodeAssign2(yyP189, yyP188);
    }
    return;

    ;
}

static void CodeAssign2(tTree yyP191, tTree yyP190)
{
    tTree T;
    if (yyP191->Kind == kAnExpr) {
        if (yyP191->AnExpr.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(yyP191->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                if (yyP190->Kind == kAnExpr) {
                    if (yyP190->AnExpr.Expr->Kind == kElementalExpr) {
                        if (Tree_IsType(yyP190->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                            {
                                if (!((TempRequired(yyP191))))
                                    goto try_rule_1;
                                {
                                    if (!((!IsScalarType(
                                            T = ElementType(
                                                yyP191->AnExpr.Expr->ElementalExpr.Elemental)))))
                                        goto try_rule_1;
                                    {
                                        WriteText("{");
                                        Indent();
                                        CCodeType(ElementType(
                                            yyP191->AnExpr.Expr->ElementalExpr.Elemental));
                                        WriteText(" TMP");
                                        CCodeTypeIdChkConst(
                                            ElementType(
                                                yyP191->AnExpr.Expr->ElementalExpr.Elemental),
                                            yyP191->AnExpr.Expr->ElementalExpr.Pos);
                                        WriteText(";");
                                        NewLine();
                                        WriteText("INT len = ");
                                        GenElementSize(yyP191->AnExpr.Expr->ElementalExpr.Elemental,
                                                       T);
                                        WriteText("; ");
                                        NewLine();
                                        GenChkDims(yyP191->AnExpr.Expr->ElementalExpr.Elemental, T,
                                                   yyP190->AnExpr.Expr->ElementalExpr.Elemental,
                                                   ExprType(yyP190->AnExpr.Expr));
                                        WriteStr(ASSIGN);
                                        WriteText("(TMP,");
                                        CodeArrayExpr(yyP190->AnExpr.Expr, true);
                                        WriteText(",len); ");
                                        NewLine();
                                        CodeAssign(yyP191->AnExpr.Next, yyP190->AnExpr.Next);
                                        WriteStr(ASSIGN);
                                        WriteText("(");
                                        CodeElement(yyP191->AnExpr.Expr->ElementalExpr.Elemental,
                                                    true);
                                        WriteText(",TMP,len); ");
                                        Outdent();
                                        WriteText("}");
                                        NewLine();
                                    }
                                }
                            }
                            return;
                        try_rule_1:;

                            {
                                if (!((!IsScalarType(
                                        T = ElementType(
                                            yyP191->AnExpr.Expr->ElementalExpr.Elemental)))))
                                    goto try_rule_2;
                                {
                                    GenChkDims(yyP191->AnExpr.Expr->ElementalExpr.Elemental, T,
                                               yyP190->AnExpr.Expr->ElementalExpr.Elemental,
                                               ExprType(yyP190->AnExpr.Expr));
                                    WriteStr(ASSIGN);
                                    WriteText("(");
                                    CodeElement(yyP191->AnExpr.Expr->ElementalExpr.Elemental, true);
                                    WriteText(",");
                                    CodeArrayExpr(yyP190->AnExpr.Expr, true);
                                    WriteText(",");
                                    GenElementSize(yyP191->AnExpr.Expr->ElementalExpr.Elemental, T);
                                    WriteText("); ");
                                    NewLine();
                                    CodeAssign(yyP191->AnExpr.Next, yyP190->AnExpr.Next);
                                }
                            }
                            return;
                        try_rule_2:;
                        }
                    }
                    {
                        if (!((!TempRequired(yyP191))))
                            goto try_rule_3;
                        {
                            CodeAssign(yyP191->AnExpr.Next, yyP190->AnExpr.Next);
                            CodeElement(yyP191->AnExpr.Expr->ElementalExpr.Elemental, false);
                            WriteText(" = ");
                            CodeExpr(yyP190->AnExpr.Expr);
                            WriteText("; ");
                            NewLine();
                        }
                    }
                    return;
                try_rule_3:;

                    if (yyP190->AnExpr.Expr->Kind == kElementalExpr) {
                        if (Tree_IsType(yyP190->AnExpr.Expr->ElementalExpr.Elemental,
                                        kIdentifier)) {
                            {
                                if (!((Tree_IsType(SymbolKind(yyP190->AnExpr.Expr->ElementalExpr
                                                                  .Elemental->Identifier.Sym),
                                                   kAVal))))
                                    goto try_rule_4;
                                {
                                    CodeAssign(yyP191->AnExpr.Next, yyP190->AnExpr.Next);
                                    CodeElement(yyP191->AnExpr.Expr->ElementalExpr.Elemental,
                                                false);
                                    WriteText(" = ");
                                    CodeExpr(yyP190->AnExpr.Expr);
                                    WriteText("; ");
                                    NewLine();
                                }
                            }
                            return;
                        try_rule_4:;
                        }
                    }
                    {
                        WriteText("{");
                        Indent();
                        CCodeType(ElementType(yyP191->AnExpr.Expr->ElementalExpr.Elemental));
                        WriteText(" TMP = ");
                        CodeExpr(yyP190->AnExpr.Expr);
                        WriteText("; ");
                        NewLine();
                        CodeAssign(yyP191->AnExpr.Next, yyP190->AnExpr.Next);
                        CodeElement(yyP191->AnExpr.Expr->ElementalExpr.Elemental, false);
                        WriteText(" = TMP;");
                        Outdent();
                        WriteText("}");
                        NewLine();
                    }
                    return;
                }
            }
        }
    }
    {
        PassFailed("Unbalanced assignment list");
    }
    return;

    ;
}

static void GenChkDims(tTree yyP195, tTree yyP194, tTree yyP193, tTree yyP192)
{
    if (Tree_IsType(yyP194, kArray)) {
        if (yyP193->Kind == kRange) {
            if (Tree_IsType(yyP192, kArray)) {
                {
                    WriteStr(CHK);
                    WriteText("(");
                    CodeSizeOp(yyP195, yyP194);
                    WriteText("==");
                    CodeSizeOp(yyP193, yyP192);
                    WriteText(",");
                    WriteStr(MSG_ASM);
                    WriteText(");");
                    NewLine();
                    GenChkDims(yyP195, yyP194->Array.Type, yyP193->Range.Next, yyP192->Array.Type);
                }
                return;
            }
        }
        if (Tree_IsType(yyP192, kArray)) {
            {
                if (!((IsConstExpr(yyP194->Array.Expr))))
                    goto try_rule_2;
                {
                    if (!((IsConstExpr(yyP192->Array.Expr))))
                        goto try_rule_2;
                    {
                        GenChkDims(yyP195, yyP194->Array.Type, yyP193, yyP192->Array.Type);
                    }
                }
            }
            return;
        try_rule_2:;

            {
                WriteStr(CHK);
                WriteText("(");
                CodeSizeOp(yyP195, yyP194);
                WriteText("==");
                CodeSizeOp(yyP193, yyP192);
                WriteText(",");
                WriteStr(MSG_ASM);
                WriteText(");");
                NewLine();
                GenChkDims(yyP195, yyP194->Array.Type, yyP193, yyP192->Array.Type);
            }
            return;
        }
    }
    return;

    ;
}

static void GenInstance(tTree DP, tTree yyP197, tIdent yyP196)
{
    bool comma = false;
    int lab;
    if (Tree_IsType(DP, kDefProc)) {
        {
            if (!((IsAtomicProc(DP))))
                goto try_rule_1;
            {
                GenAtomicInstance(DP->DefProc.Sym, DP->DefProc.Formals, yyP197);
            }
        }
        return;
    try_rule_1:;

        {
            GenNonAtomicInstance(DP->DefProc.Sym, DP->DefProc.Formals, yyP197, yyP196);
        }
        return;
    }
    if (DP->Kind == kPrototypeProc) {
        {
            if (!((DP->PrototypeProc.Lang == xxOccam)))
                goto try_rule_3;
            {
                GenNonAtomicInstance(DP->PrototypeProc.Sym, DP->PrototypeProc.Formals, yyP197,
                                     yyP196);
            }
        }
        return;
    try_rule_3:;

        {
            if (!((DP->PrototypeProc.Lang == xxAtomicOccam)))
                goto try_rule_4;
            {
                GenAtomicInstance(DP->PrototypeProc.Sym, DP->PrototypeProc.Formals, yyP197);
            }
        }
        return;
    try_rule_4:;

        {
            if (!((DP->PrototypeProc.Lang == xxC)))
                goto try_rule_5;
            {
                GenCInstance(DP->PrototypeProc.Sym, DP->PrototypeProc.Formals, yyP197);
            }
        }
        return;
    try_rule_5:;

        {
            if (!((DP->PrototypeProc.Lang == xxF90)))
                goto try_rule_6;
            {
                GenF90Instance(DP->PrototypeProc.Sym, DP->PrototypeProc.Formals, yyP197);
            }
        }
        return;
    try_rule_6:;

        {
            if (!((DP->PrototypeProc.Lang == xxF77)))
                goto try_rule_7;
            {
                Message("Fortran 77 interface not yet implemented", xxError, DP->PrototypeProc.Pos);
            }
        }
        return;
    try_rule_7:;
    }
    PassFailed("GenInstance");
    ;
}

static void GenAtomicInstance(tSymbol yyP200, tTree yyP199, tTree yyP198)
{
    bool comma = false;
    {
        WriteSym(yyP200);
        WriteText("(");
        if (!((NeedsChain(SymbolKind(yyP200)))))
            goto try_rule_1;
        {
            WriteText("FP");
            CodeIndirect(yyP200, CurProc);
            comma = true;
            if (!((false)))
                goto try_rule_1;
        }
    }
    return;
try_rule_1:;

    {
        GenParams(yyP199, yyP198, comma);
        WriteText(");");
        NewLine();
    }
    return;

    ;
}

static void GenNonAtomicInstance(tSymbol yyP204, tTree yyP203, tTree yyP202, tIdent yyP201)
{
    int lab;
    {
        if (!((IsPrototype(SymbolKind(yyP204)))))
            goto try_rule_1;
        {
            GenExtParams(yyP203, yyP202, yyP201, 0);
            GenChain(yyP201, yyP204, true);
            if (!((false)))
                goto try_rule_1;
        }
    }
    return;
try_rule_1:;

    {
        if (!((!IsPrototype(SymbolKind(yyP204)))))
            goto try_rule_2;
        {
            GenIntParams(yyP203, yyP202, yyP201, NoSymbol);
            GenChain(yyP201, yyP204, (IsTopLevel(yyP204)));
            if (!((false)))
                goto try_rule_2;
        }
    }
    return;
try_rule_2:;

    {
        lab = NewLabel();
        WriteText("CALL(");
        WriteSym(yyP204);
        WriteText(",&FP->");
        WriteId(yyP201);
        WriteText(",");
        WriteInt(lab);
        WriteText(",\"");
        WriteSym(yyP204);
        WriteText("\");");
        NewLine();
        WriteLabel(lab);
    }
    return;

    ;
}

static void GenCInstance(tSymbol yyP207, tTree yyP206, tTree yyP205)
{
    {
        GenCTemps(yyP206, yyP205, 0);
        WriteId(Symbol(yyP207).Id);
        WriteText("(");
        GenCParams(yyP206, yyP205, false);
        WriteText(");");
        NewLine();
        GenCResults(yyP206, yyP205, 0);
    }
    return;

    ;
}

static void GenCTemps(tTree yyP210, tTree yyP209, bool yyP208)
{
    if (yyP209->Kind == kNoExpr) {
        return;
    }
    if (yyP210->Kind == kAFormal) {
        if (yyP209->Kind == kAnExpr) {
            if (yyP209->AnExpr.Expr->Kind == kElementalExpr) {
                if (Tree_IsType(yyP209->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                    {
                        if (!((IsByteArray(yyP210->AFormal.Type))))
                            goto try_rule_2;
                        {
                            GenCTemps(yyP210->AFormal.Next, yyP209->AnExpr.Next, yyP208 + 1);
                        }
                    }
                    return;
                try_rule_2:;
                }
            }
            {
                GenCTemps(yyP210->AFormal.Next, yyP209->AnExpr.Next, yyP208 + 1);
            }
            return;
        }
    }
    PassFailed("GenCTemps");
    ;
}

static void GenCParams(tTree yyP213, tTree yyP212, bool yyP211)
{
    if (yyP212->Kind == kNoExpr) {
        return;
    }
    if (yyP213->Kind == kAFormal) {
        if (Tree_IsType(yyP213->AFormal.Type, kArray)) {
            if (yyP212->Kind == kAnExpr) {
                if (yyP212->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP212->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            if (!((IsChanType(ArrayPrimType(yyP213->AFormal.Type)))))
                                goto try_rule_2;
                            {
                                WriteText("(");
                                CCodeType(ArrayPrimType(yyP213->AFormal.Type));
                                WriteText("**)");
                                CodeChannelElement(yyP212->AnExpr.Expr->ElementalExpr.Elemental,
                                                   true);
                                GenCParams(yyP213->AFormal.Next, yyP212->AnExpr.Next, true);
                            }
                        }
                        return;
                    try_rule_2:;

                        {
                            GenComma(yyP211);
                            WriteText("(");
                            CCodeType(yyP213->AFormal.Type);
                            WriteText("*)");
                            CodeElement(yyP212->AnExpr.Expr->ElementalExpr.Elemental, true);
                            GenCParams(yyP213->AFormal.Next, yyP212->AnExpr.Next, true);
                        }
                        return;
                    }
                }
            }
        }
        if (yyP213->AFormal.By->Kind == kByRef) {
            if (yyP212->Kind == kAnExpr) {
                if (yyP212->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP212->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            if (!((IsChanType(
                                    ElementType(yyP212->AnExpr.Expr->ElementalExpr.Elemental)))))
                                goto try_rule_4;
                            {
                                GenComma(yyP211);
                                CodeChannelElement(yyP212->AnExpr.Expr->ElementalExpr.Elemental,
                                                   false);
                                GenCParams(yyP213->AFormal.Next, yyP212->AnExpr.Next, true);
                            }
                        }
                        return;
                    try_rule_4:;

                        {
                            GenComma(yyP211);
                            CodeElement(yyP212->AnExpr.Expr->ElementalExpr.Elemental, true);
                            GenParams(yyP213->AFormal.Next, yyP212->AnExpr.Next, true);
                        }
                        return;
                    }
                }
            }
        }
        if (yyP213->AFormal.By->Kind == kByVal) {
            if (yyP212->Kind == kAnExpr) {
                {
                    GenComma(yyP211);
                    CodeExpr(yyP212->AnExpr.Expr);
                    GenParams(yyP213->AFormal.Next, yyP212->AnExpr.Next, true);
                }
                return;
            }
        }
    }
    PassFailed("GenCParams");
    ;
}

static void GenCResults(tTree yyP216, tTree yyP215, bool yyP214)
{
    if (yyP215->Kind == kNoExpr) {
        return;
    }
    if (yyP216->Kind == kAFormal) {
        if (yyP216->AFormal.By->Kind == kByRef) {
            if (yyP215->Kind == kAnExpr) {
                if (yyP215->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP215->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            if (!((IsByteArray(yyP216->AFormal.Type))))
                                goto try_rule_2;
                            {
                                GenCResults(yyP216->AFormal.Next, yyP215->AnExpr.Next, yyP214 + 1);
                            }
                        }
                        return;
                    try_rule_2:;
                    }
                }
            }
        }
        if (yyP215->Kind == kAnExpr) {
            {
                GenCResults(yyP216->AFormal.Next, yyP215->AnExpr.Next, yyP214 + 1);
            }
            return;
        }
    }
    PassFailed("GenCResults");
    ;
}

static void GenF90Instance(tSymbol yyP219, tTree yyP218, tTree yyP217)
{
    {
        WriteText("{");
        Indent();
        NewLine();
        GenF90Temps(yyP218, yyP217, 0);
        GenF90Inits(yyP218, yyP217, 0);
        WriteId(CalcModule(SymbolKind(yyP219)));
        WriteText("_MP_");
        WriteId(Symbol(yyP219).Id);
        WriteText("(");
        GenF90Params(yyP218, yyP217, 0, false);
        GenF90CharParams(yyP218, yyP217, 0);
        WriteText(");");
        NewLine();
        GenF90Results(yyP218, yyP217, 0);
        Outdent();
        WriteText("}");
        NewLine();
    }
    return;

    ;
}

static void GenF90Temps(tTree yyP222, tTree yyP221, int yyP220)
{
    if (yyP221->Kind == kNoExpr) {
        return;
    }
    if (yyP222->Kind == kAFormal) {
        if (Tree_IsType(yyP222->AFormal.Type, kArray)) {
            if (Tree_IsType(yyP222->AFormal.Type->Array.Type, kByte)) {
                if (yyP221->Kind == kAnExpr) {
                    if (yyP221->AnExpr.Expr->Kind == kElementalExpr) {
                        if (Tree_IsType(yyP221->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                            {
                                GenF90Temps(yyP222->AFormal.Next, yyP221->AnExpr.Next, yyP220 + 1);
                            }
                            return;
                        }
                    }
                }
            }
            if (yyP221->Kind == kAnExpr) {
                if (yyP221->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP221->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            if (!((!IsBoundedType(yyP222->AFormal.Type))))
                                goto try_rule_3;
                            {
                                if (!((IsByteArray(yyP222->AFormal.Type))))
                                    goto try_rule_3;
                                {
                                    WriteText("ChDope");
                                    WriteInt(CountArrayDims(yyP222->AFormal.Type) - 1);
                                    WriteText(" TMP");
                                    WriteInt(yyP220);
                                    WriteText(";");
                                    NewLine();
                                    GenF90Temps(yyP222->AFormal.Next, yyP221->AnExpr.Next,
                                                yyP220 + 1);
                                }
                            }
                        }
                        return;
                    try_rule_3:;

                        {
                            if (!((!IsBoundedType(yyP222->AFormal.Type))))
                                goto try_rule_4;
                            {
                                WriteText("Dope");
                                WriteInt(CountArrayDims(yyP222->AFormal.Type));
                                WriteText(" TMP");
                                WriteInt(yyP220);
                                WriteText(";");
                                NewLine();
                                GenF90Temps(yyP222->AFormal.Next, yyP221->AnExpr.Next, yyP220 + 1);
                            }
                        }
                        return;
                    try_rule_4:;
                    }
                }
            }
        }
        if (yyP221->Kind == kAnExpr) {
            if (yyP221->AnExpr.Expr->Kind == kElementalExpr) {
                if (Tree_IsType(yyP221->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                    {
                        if (!((IsScalarType(yyP222->AFormal.Type))))
                            goto try_rule_5;
                        {
                            if (!((IsConstExpr(yyP221->AnExpr.Expr))))
                                goto try_rule_5;
                            {
                                CCodeType(yyP222->AFormal.Type);
                                WriteText(" TMP");
                                WriteInt(yyP220);
                                WriteText(" = ");
                                CodeExpr(yyP221->AnExpr.Expr);
                                WriteText(";");
                                NewLine();
                                GenF90Temps(yyP222->AFormal.Next, yyP221->AnExpr.Next, yyP220 + 1);
                            }
                        }
                    }
                    return;
                try_rule_5:;

                    {
                        GenF90Temps(yyP222->AFormal.Next, yyP221->AnExpr.Next, yyP220 + 1);
                    }
                    return;
                }
            }
            {
                CCodeType(yyP222->AFormal.Type);
                WriteText(" TMP");
                WriteInt(yyP220);
                WriteText(" = ");
                CodeExpr(yyP221->AnExpr.Expr);
                NewLine();
                GenF90Temps(yyP222->AFormal.Next, yyP221->AnExpr.Next, yyP220 + 1);
            }
            return;
        }
    }
    PassFailed("GenF90Temps");
    ;
}

static void GenF90Inits(tTree yyP225, tTree yyP224, int yyP223)
{
    int tmp;
    if (yyP224->Kind == kNoExpr) {
        return;
    }
    if (yyP225->Kind == kAFormal) {
        if (Tree_IsType(yyP225->AFormal.Type, kArray)) {
            if (Tree_IsType(yyP225->AFormal.Type->Array.Type, kByte)) {
                if (yyP224->Kind == kAnExpr) {
                    {
                        GenF90Inits(yyP225->AFormal.Next, yyP224->AnExpr.Next, yyP223 + 1);
                    }
                    return;
                }
            }
            if (yyP224->Kind == kAnExpr) {
                if (yyP224->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP224->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            if (!((!IsBoundedType(yyP225->AFormal.Type))))
                                goto try_rule_3;
                            {
                                if (!((IsByteArray(yyP225->AFormal.Type))))
                                    goto try_rule_3;
                                {
                                    WriteText("TMP");
                                    WriteInt(yyP223);
                                    WriteText(".offset = 0; ");
                                    NewLine();
                                    WriteText("TMP");
                                    WriteInt(yyP223);
                                    WriteText(".addr = (Pointer)");
                                    CodeElement(yyP224->AnExpr.Expr->ElementalExpr.Elemental, true);
                                    WriteText(";");
                                    NewLine();
                                    GenF90DopeInits(
                                        yyP225->AFormal.Type, ExprType(yyP224->AnExpr.Expr),
                                        yyP224->AnExpr.Expr->ElementalExpr.Elemental, yyP223,
                                        CountArrayDims(yyP225->AFormal.Type) - 2);
                                    GenF90Inits(yyP225->AFormal.Next, yyP224->AnExpr.Next,
                                                yyP223 + 1);
                                }
                            }
                        }
                        return;
                    try_rule_3:;

                        {
                            if (!((!IsBoundedType(yyP225->AFormal.Type))))
                                goto try_rule_4;
                            {
                                WriteText("TMP");
                                WriteInt(yyP223);
                                WriteText(".offset = 0; ");
                                NewLine();
                                WriteText("TMP");
                                WriteInt(yyP223);
                                WriteText(".addr = (Pointer)");
                                CodeElement(yyP224->AnExpr.Expr->ElementalExpr.Elemental, true);
                                WriteText(";");
                                NewLine();
                                GenF90DopeInits(yyP225->AFormal.Type, ExprType(yyP224->AnExpr.Expr),
                                                yyP224->AnExpr.Expr->ElementalExpr.Elemental,
                                                yyP223, CountArrayDims(yyP225->AFormal.Type) - 1);
                                GenF90Inits(yyP225->AFormal.Next, yyP224->AnExpr.Next, yyP223 + 1);
                            }
                        }
                        return;
                    try_rule_4:;
                    }
                }
            }
        }
        if (yyP224->Kind == kAnExpr) {
            {
                GenF90Inits(yyP225->AFormal.Next, yyP224->AnExpr.Next, yyP223 + 1);
            }
            return;
        }
    }
    PassFailed("GenF90Inits");
    ;
}

static void GenF90DopeInits(tTree yyP230, tTree yyP229, tTree yyP228, int yyP227, int yyP226)
{
    int extent;
    {
        WriteText("TMP");
        WriteInt(yyP227);
        WriteText(".dim[");
        WriteInt(yyP226);
        WriteText("].lower = 0;");
        WriteText("TMP");
        WriteInt(yyP227);
        WriteText(".dim[");
        WriteInt(yyP226);
        WriteText("].extent = ");
        GenArrayDimSize(yyP229, yyP228);
        WriteText(";");
        if (!((false)))
            goto try_rule_1;
    }
    return;
try_rule_1:;

    if (Tree_IsType(yyP229, kArray)) {
        {
            if (!((yyP226 == 0)))
                goto try_rule_2;
            {
                if (!((IsByteArray(yyP229->Array.Type))))
                    goto try_rule_2;
                {
                    WriteText("TMP");
                    WriteInt(yyP227);
                    WriteText(".len = ");
                    GenArrayDimSize(yyP229->Array.Type, yyP228);
                    WriteText(";");
                    NewLine();
                    WriteText("TMP");
                    WriteInt(yyP227);
                    WriteText(".dim[0].mult = ");
                    GenArrayDimSize(yyP229->Array.Type, yyP228);
                    WriteText(";");
                    NewLine();
                }
            }
        }
        return;
    try_rule_2:;

        {
            if (!((yyP226 > 0)))
                goto try_rule_3;
            {
                GenF90DopeInits(yyP230, yyP229->Array.Type, yyP228, yyP227, yyP226 - 1);
                if (!((false)))
                    goto try_rule_3;
            }
        }
        return;
    try_rule_3:;

        {
            if (!((yyP226 > 0)))
                goto try_rule_4;
            {
                WriteText("TMP");
                WriteInt(yyP227);
                WriteText(".dim[");
                WriteInt(yyP226);
                WriteText("].mult = ");
                WriteText("TMP");
                WriteInt(yyP227);
                WriteText(".dim[");
                WriteInt(yyP226 - 1);
                WriteText("].mult * ");
                GenArrayDimSize(yyP229->Array.Type, yyP228);
                WriteText(";");
                NewLine();
            }
        }
        return;
    try_rule_4:;

        {
            WriteText("TMP");
            WriteInt(yyP227);
            WriteText(".dim[");
            WriteInt(yyP226);
            WriteText("].mult = sizeof(");
            CCodeType(yyP229->Array.Type);
            WriteText(");");
            NewLine();
        }
        return;
    }
    return;

    ;
}

static void GenF90Params(tTree yyP234, tTree yyP233, int yyP232, bool yyP231)
{
    if (yyP233->Kind == kNoExpr) {
        return;
    }
    if (yyP234->Kind == kAFormal) {
        if (Tree_IsType(yyP234->AFormal.Type, kArray)) {
            if (Tree_IsType(yyP234->AFormal.Type->Array.Type, kByte)) {
                if (yyP233->Kind == kAnExpr) {
                    if (yyP233->AnExpr.Expr->Kind == kElementalExpr) {
                        if (Tree_IsType(yyP233->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                            {
                                GenComma(yyP231);
                                WriteText("(");
                                CCodeType(ArrayPrimType(yyP234->AFormal.Type));
                                WriteText("*)");
                                CodeElement(yyP233->AnExpr.Expr->ElementalExpr.Elemental, true);
                                GenF90Params(yyP234->AFormal.Next, yyP233->AnExpr.Next, yyP232 + 1,
                                             true);
                            }
                            return;
                        }
                    }
                }
            }
            if (yyP233->Kind == kAnExpr) {
                if (yyP233->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP233->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            if (!((IsBoundedType(yyP234->AFormal.Type))))
                                goto try_rule_3;
                            {
                                GenComma(yyP231);
                                WriteText("(");
                                CCodeType(ArrayPrimType(yyP234->AFormal.Type));
                                WriteText("*)");
                                CodeElement(yyP233->AnExpr.Expr->ElementalExpr.Elemental, true);
                                GenF90Params(yyP234->AFormal.Next, yyP233->AnExpr.Next, yyP232 + 1,
                                             true);
                            }
                        }
                        return;
                    try_rule_3:;

                        {
                            GenComma(yyP231);
                            WriteText("&TMP");
                            WriteInt(yyP232);
                            GenF90Params(yyP234->AFormal.Next, yyP233->AnExpr.Next, yyP232 + 1,
                                         true);
                        }
                        return;
                    }
                }
            }
        }
        if (yyP233->Kind == kAnExpr) {
            if (yyP233->AnExpr.Expr->Kind == kElementalExpr) {
                if (Tree_IsType(yyP233->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                    {
                        if (!((IsScalarType(yyP234->AFormal.Type))))
                            goto try_rule_5;
                        {
                            if (!((IsConstExpr(yyP233->AnExpr.Expr))))
                                goto try_rule_5;
                            {
                                GenComma(yyP231);
                                WriteText("&TMP");
                                WriteInt(yyP232);
                                GenF90Params(yyP234->AFormal.Next, yyP233->AnExpr.Next, yyP232 + 1,
                                             true);
                            }
                        }
                    }
                    return;
                try_rule_5:;

                    {
                        GenComma(yyP231);
                        CodeElement(yyP233->AnExpr.Expr->ElementalExpr.Elemental, true);
                        GenF90Params(yyP234->AFormal.Next, yyP233->AnExpr.Next, yyP232 + 1, true);
                    }
                    return;
                }
            }
            {
                GenComma(yyP231);
                WriteText("&TMP");
                WriteInt(yyP232);
                GenF90Params(yyP234->AFormal.Next, yyP233->AnExpr.Next, yyP232 + 1, true);
            }
            return;
        }
    }
    PassFailed("GenF90Params");
    ;
}

static void GenF90CharParams(tTree yyP237, tTree yyP236, int yyP235)
{
    if (yyP236->Kind == kNoExpr) {
        return;
    }
    if (yyP237->Kind == kAFormal) {
        if (Tree_IsType(yyP237->AFormal.Type, kArray)) {
            if (Tree_IsType(yyP237->AFormal.Type->Array.Type, kByte)) {
                if (yyP236->Kind == kAnExpr) {
                    if (yyP236->AnExpr.Expr->Kind == kElementalExpr) {
                        if (Tree_IsType(yyP236->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                            {
                                GenComma(true);
                                GenArrayDimSize(ExprType(yyP236->AnExpr.Expr),
                                                yyP236->AnExpr.Expr->ElementalExpr.Elemental);
                                GenF90CharParams(yyP237->AFormal.Next, yyP236->AnExpr.Next,
                                                 yyP235 + 1);
                            }
                            return;
                        }
                    }
                }
            }
            if (yyP236->Kind == kAnExpr) {
                if (yyP236->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP236->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            if (!((IsByteArray(yyP237->AFormal.Type))))
                                goto try_rule_3;
                            {
                                GenComma(true);
                                WriteText("TMP");
                                WriteInt(yyP235);
                                WriteText(".len");
                                GenF90CharParams(yyP237->AFormal.Next, yyP236->AnExpr.Next,
                                                 yyP235 + 1);
                            }
                        }
                        return;
                    try_rule_3:;
                    }
                }
            }
        }
        if (yyP236->Kind == kAnExpr) {
            {
                GenF90CharParams(yyP237->AFormal.Next, yyP236->AnExpr.Next, yyP235 + 1);
            }
            return;
        }
    }
    PassFailed("GenF90CharParams");
    ;
}

static void GenF90Results(tTree yyP240, tTree yyP239, int yyP238)
{
    if (yyP239->Kind == kNoExpr) {
        return;
    }
    if (yyP240->Kind == kAFormal) {
        if (yyP239->Kind == kAnExpr) {
            if (yyP239->AnExpr.Expr->Kind == kElementalExpr) {
                if (Tree_IsType(yyP239->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                    {
                        if (!((IsBoundedType(yyP240->AFormal.Type))))
                            goto try_rule_2;
                        {
                            GenF90Results(yyP240->AFormal.Next, yyP239->AnExpr.Next, yyP238 + 1);
                        }
                    }
                    return;
                try_rule_2:;
                }
            }
            {
                GenF90Results(yyP240->AFormal.Next, yyP239->AnExpr.Next, yyP238 + 1);
            }
            return;
        }
        if (Tree_IsType(yyP240->AFormal.Type, kArray)) {
            if (yyP239->Kind == kAnExpr) {
                if (yyP239->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP239->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            GenF90Results(yyP240->AFormal.Next, yyP239->AnExpr.Next, yyP238 + 1);
                        }
                        return;
                    }
                }
            }
        }
    }
    PassFailed("GenF90Results");
    ;
}

static void GenArrayDimSize(tTree yyP242, tTree yyP241)
{
    if (Tree_IsType(yyP242, kArray)) {
        if (yyP242->Array.Expr->Kind == kUnBound) {
            {
                CodeSym(GetElementSymbol(yyP241));
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP242));
            }
            return;
        }
        {
            WriteInt(ValConstInt(yyP242->Array.Expr));
        }
        return;
    }
    PassFailed("GenArrayDimSize");
    ;
}

static void GenExtParams(tTree yyP246, tTree yyP245, tIdent yyP244, int yyP243)
{
    if (Tree_IsType(yyP246, kNoFormal)) {
        if (yyP245->Kind == kNoExpr) {
            return;
        }
    }
    if (yyP246->Kind == kAFormal) {
        if (yyP245->Kind == kAnExpr) {
            {
                if (!((IsTimerType(yyP246->AFormal.Type))))
                    goto try_rule_2;
                {
                    GenExtParams(yyP246->AFormal.Next, yyP245->AnExpr.Next, yyP244, yyP243);
                }
            }
            return;
        try_rule_2:;
        }
        if (Tree_IsType(yyP246->AFormal.Type, kArray)) {
            if (yyP245->Kind == kAnExpr) {
                {
                    GenExtArrayParams(yyP246->AFormal.Type, ExprType(yyP245->AnExpr.Expr),
                                      yyP245->AnExpr.Expr, yyP244, yyP243);
                    GenExtParams(yyP246->AFormal.Next, yyP245->AnExpr.Next, yyP244, yyP243 + 1);
                }
                return;
            }
        }
        if (yyP246->AFormal.By->Kind == kByRef) {
            if (yyP245->Kind == kAnExpr) {
                if (yyP245->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP245->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            if (!((IsChanType(
                                    ElementType(yyP245->AnExpr.Expr->ElementalExpr.Elemental)))))
                                goto try_rule_4;
                            {
                                WriteText("FP->");
                                WriteId(yyP244);
                                WriteText(".");
                                WriteStr(PRM);
                                WriteInt(yyP243);
                                WriteText("=");
                                CodeChannelElement(yyP245->AnExpr.Expr->ElementalExpr.Elemental,
                                                   false);
                                WriteText(";");
                                NewLine();
                                GenExtParams(yyP246->AFormal.Next, yyP245->AnExpr.Next, yyP244,
                                             yyP243 + 1);
                            }
                        }
                        return;
                    try_rule_4:;

                        {
                            WriteText("FP->");
                            WriteId(yyP244);
                            WriteText(".");
                            WriteStr(PRM);
                            WriteInt(yyP243);
                            WriteText("=");
                            CodeElement(yyP245->AnExpr.Expr->ElementalExpr.Elemental, true);
                            WriteText(";");
                            NewLine();
                            GenExtParams(yyP246->AFormal.Next, yyP245->AnExpr.Next, yyP244,
                                         yyP243 + 1);
                        }
                        return;
                    }
                }
            }
        }
        if (yyP246->AFormal.By->Kind == kByVal) {
            if (yyP245->Kind == kAnExpr) {
                {
                    WriteText("FP->");
                    WriteId(yyP244);
                    WriteText(".");
                    WriteStr(PRM);
                    WriteInt(yyP243);
                    WriteText("=");
                    CodeExpr(yyP245->AnExpr.Expr);
                    WriteText(";");
                    NewLine();
                    GenExtParams(yyP246->AFormal.Next, yyP245->AnExpr.Next, yyP244, yyP243 + 1);
                }
                return;
            }
        }
    }
    PassFailed("GenExtParams");
    ;
}

static void GenExtArrayParams(tTree yyP251, tTree yyP250, tTree yyP249, tIdent yyP248, int yyP247)
{
    if (Tree_IsType(yyP251, kArray)) {
        if (yyP251->Array.Expr->Kind == kUnBound) {
            if (Tree_IsType(yyP250, kArray)) {
                if (yyP250->Array.Expr->Kind == kUnBound) {
                    if (yyP249->Kind == kElementalExpr) {
                        if (Tree_IsType(yyP249->ElementalExpr.Elemental, kElement)) {
                            {
                                WriteText("FP->");
                                WriteId(yyP248);
                                WriteText(".");
                                WriteStr(PRM);
                                WriteInt(yyP247);
                                WriteStr(DIM);
                                WriteInt(TypeDepth(yyP251));
                                WriteText("=");
                                CodeSym(GetElementSymbol(yyP249->ElementalExpr.Elemental));
                                WriteStr(DIM);
                                WriteInt(TypeDepth(yyP250));
                                WriteText(";");
                                NewLine();
                                GenExtArrayParams(yyP251->Array.Type, yyP250->Array.Type, yyP249,
                                                  yyP248, yyP247);
                            }
                            return;
                        }
                    }
                }
                {
                    WriteText("FP->");
                    WriteId(yyP248);
                    WriteText(".");
                    WriteStr(PRM);
                    WriteInt(yyP247);
                    WriteStr(DIM);
                    WriteInt(TypeDepth(yyP251));
                    WriteText("=");
                    CodeExpr(yyP250->Array.Expr);
                    WriteText(";");
                    NewLine();
                    GenExtArrayParams(yyP251->Array.Type, yyP250->Array.Type, yyP249, yyP248,
                                      yyP247);
                }
                return;
            }
        }
        if (Tree_IsType(yyP250, kArray)) {
            if (yyP250->Array.Expr->Kind == kUnBound) {
                if (yyP249->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP249->ElementalExpr.Elemental, kElement)) {
                        {
                            WriteStr(CHK);
                            WriteText("(");
                            CodeExpr(yyP251->Array.Expr);
                            WriteText("==");
                            CodeSym(GetElementSymbol(yyP249->ElementalExpr.Elemental));
                            WriteStr(DIM);
                            WriteInt(TypeDepth(yyP250));
                            WriteText(",");
                            WriteStr(MSG_ASM);
                            WriteText(");");
                            NewLine();
                            GenExtArrayParams(yyP251->Array.Type, yyP250->Array.Type, yyP249,
                                              yyP248, yyP247);
                        }
                        return;
                    }
                }
            }
            {
                if (!((IsConstInt(yyP251->Array.Expr))))
                    goto try_rule_4;
                {
                    if (!((IsConstInt(yyP250->Array.Expr))))
                        goto try_rule_4;
                    {
                        GenExtArrayParams(yyP251->Array.Type, yyP250->Array.Type, yyP249, yyP248,
                                          yyP247);
                    }
                }
            }
            return;
        try_rule_4:;

            {
                WriteStr(CHK);
                WriteText("(");
                CodeExpr(yyP251->Array.Expr);
                WriteText("==");
                CodeExpr(yyP250->Array.Expr);
                WriteText(",");
                WriteStr(MSG_ASM);
                WriteText(");");
                NewLine();
                GenExtArrayParams(yyP251->Array.Type, yyP250->Array.Type, yyP249, yyP248, yyP247);
            }
            return;
        }
    }
    if (yyP249->Kind == kElementalExpr) {
        if (Tree_IsType(yyP249->ElementalExpr.Elemental, kElement)) {
            {
                if (!((IsChanType(yyP251))))
                    goto try_rule_6;
                {
                    WriteText("FP->");
                    WriteId(yyP248);
                    WriteText(".");
                    WriteStr(PRM);
                    WriteInt(yyP247);
                    WriteText("= (");
                    CCodeType(yyP251);
                    WriteText("**)");
                    CodeChannelElement(yyP249->ElementalExpr.Elemental, true);
                    WriteText(";");
                    NewLine();
                }
            }
            return;
        try_rule_6:;

            {
                WriteText("FP->");
                WriteId(yyP248);
                WriteText(".");
                WriteStr(PRM);
                WriteInt(yyP247);
                WriteText("= (");
                CCodeType(yyP251);
                WriteText("*)");
                CodeElement(yyP249->ElementalExpr.Elemental, true);
                WriteText(";");
                NewLine();
            }
            return;
        }
    }
    {
        WNYI(yyP249, yyP249->Expr.Pos);
    }
    return;

    ;
}

static void GenIntParams(tTree yyP255, tTree yyP254, tIdent yyP253, tSymbol yyP252)
{
    if (Tree_IsType(yyP255, kNoFormal)) {
        if (yyP254->Kind == kNoExpr) {
            return;
        }
    }
    if (yyP255->Kind == kAFormal) {
        if (yyP254->Kind == kAnExpr) {
            {
                if (!((IsTimerType(yyP255->AFormal.Type))))
                    goto try_rule_2;
                {
                    GenIntParams(yyP255->AFormal.Next, yyP254->AnExpr.Next, yyP253, yyP252);
                }
            }
            return;
        try_rule_2:;
        }
        if (Tree_IsType(yyP255->AFormal.Type, kArray)) {
            if (yyP254->Kind == kAnExpr) {
                {
                    GenIntArrayParams(yyP255->AFormal.Type, ExprType(yyP254->AnExpr.Expr),
                                      yyP255->AFormal.Sym, yyP254->AnExpr.Expr, yyP253, yyP252);
                    GenIntParams(yyP255->AFormal.Next, yyP254->AnExpr.Next, yyP253, yyP252);
                }
                return;
            }
        }
        if (yyP255->AFormal.By->Kind == kByRef) {
            if (yyP254->Kind == kAnExpr) {
                if (yyP254->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP254->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            if (!((IsChanType(
                                    ElementType(yyP254->AnExpr.Expr->ElementalExpr.Elemental)))))
                                goto try_rule_4;
                            {
                                GenFrameRef(yyP253, yyP252);
                                WriteText(".");
                                WriteSym(yyP255->AFormal.Sym);
                                WriteText("=");
                                CodeChannelElement(yyP254->AnExpr.Expr->ElementalExpr.Elemental,
                                                   false);
                                WriteText(";");
                                NewLine();
                                GenIntParams(yyP255->AFormal.Next, yyP254->AnExpr.Next, yyP253,
                                             yyP252);
                            }
                        }
                        return;
                    try_rule_4:;

                        {
                            GenFrameRef(yyP253, yyP252);
                            WriteText(".");
                            WriteSym(yyP255->AFormal.Sym);
                            WriteText("=");
                            CodeElement(yyP254->AnExpr.Expr->ElementalExpr.Elemental, true);
                            WriteText(";");
                            NewLine();
                            GenIntParams(yyP255->AFormal.Next, yyP254->AnExpr.Next, yyP253, yyP252);
                        }
                        return;
                    }
                }
            }
        }
        if (yyP255->AFormal.By->Kind == kByVal) {
            if (yyP254->Kind == kAnExpr) {
                {
                    GenFrameRef(yyP253, yyP252);
                    WriteText(".");
                    WriteSym(yyP255->AFormal.Sym);
                    WriteText("=");
                    CodeExpr(yyP254->AnExpr.Expr);
                    WriteText(";");
                    NewLine();
                    GenIntParams(yyP255->AFormal.Next, yyP254->AnExpr.Next, yyP253, yyP252);
                }
                return;
            }
        }
    }
    PassFailed("GenIntParams");
    ;
}

static void GenChain(tIdent yyP258, tSymbol yyP257, bool yyP256)
{
    if (yyP256 == true) {
        {
            WriteText("FP->");
            WriteId(yyP258);
            WriteText(".Chain = NULL;");
            NewLine();
        }
        return;
    }
    {
        WriteText("FP->");
        WriteId(yyP258);
        WriteText(".Chain = ");
        WriteText("FP");
        CodeIndirect(yyP257, CurProc);
        WriteText(";");
        NewLine();
    }
    return;

    ;
}

static void GenIntArrayParams(tTree yyP264, tTree yyP263, tSymbol yyP262, tTree yyP261,
                              tIdent yyP260, tSymbol yyP259)
{
    if (Tree_IsType(yyP264, kArray)) {
        if (yyP264->Array.Expr->Kind == kUnBound) {
            if (Tree_IsType(yyP263, kArray)) {
                if (yyP263->Array.Expr->Kind == kUnBound) {
                    if (yyP261->Kind == kElementalExpr) {
                        if (Tree_IsType(yyP261->ElementalExpr.Elemental, kElement)) {
                            {
                                GenFrameRef(yyP260, yyP259);
                                WriteText(".");
                                WriteSym(yyP262);
                                WriteStr(DIM);
                                WriteInt(TypeDepth(yyP264));
                                WriteText("=");
                                CodeSym(GetElementSymbol(yyP261->ElementalExpr.Elemental));
                                WriteStr(DIM);
                                WriteInt(TypeDepth(yyP263));
                                WriteText(";");
                                NewLine();
                                GenIntArrayParams(yyP264->Array.Type, yyP263->Array.Type, yyP262,
                                                  yyP261, yyP260, yyP259);
                            }
                            return;
                        }
                    }
                }
                {
                    GenFrameRef(yyP260, yyP259);
                    WriteText(".");
                    WriteSym(yyP262);
                    WriteStr(DIM);
                    WriteInt(TypeDepth(yyP264));
                    WriteText("=");
                    CodeExpr(yyP263->Array.Expr);
                    WriteText(";");
                    NewLine();
                    GenIntArrayParams(yyP264->Array.Type, yyP263->Array.Type, yyP262, yyP261,
                                      yyP260, yyP259);
                }
                return;
            }
        }
        if (Tree_IsType(yyP263, kArray)) {
            if (yyP263->Array.Expr->Kind == kUnBound) {
                if (yyP261->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP261->ElementalExpr.Elemental, kElement)) {
                        {
                            WriteStr(CHK);
                            WriteText("(");
                            CodeExpr(yyP264->Array.Expr);
                            WriteText("==");
                            CodeSym(GetElementSymbol(yyP261->ElementalExpr.Elemental));
                            WriteStr(DIM);
                            WriteInt(TypeDepth(yyP263));
                            WriteText(",");
                            WriteStr(MSG_ASM);
                            WriteText(");");
                            NewLine();
                            GenIntArrayParams(yyP264->Array.Type, yyP263->Array.Type, yyP262,
                                              yyP261, yyP260, yyP259);
                        }
                        return;
                    }
                }
            }
            {
                if (!((IsConstInt(yyP264->Array.Expr))))
                    goto try_rule_4;
                {
                    if (!((IsConstInt(yyP263->Array.Expr))))
                        goto try_rule_4;
                    {
                        GenIntArrayParams(yyP264->Array.Type, yyP263->Array.Type, yyP262, yyP261,
                                          yyP260, yyP259);
                    }
                }
            }
            return;
        try_rule_4:;

            {
                WriteStr(CHK);
                WriteText("(");
                CodeExpr(yyP264->Array.Expr);
                WriteText("==");
                CodeExpr(yyP263->Array.Expr);
                WriteText(",");
                WriteStr(MSG_ASM);
                WriteText(");");
                NewLine();
                GenIntArrayParams(yyP264->Array.Type, yyP263->Array.Type, yyP262, yyP261, yyP260,
                                  yyP259);
            }
            return;
        }
    }
    if (yyP261->Kind == kElementalExpr) {
        if (Tree_IsType(yyP261->ElementalExpr.Elemental, kElement)) {
            {
                if (!((IsChanType(yyP264))))
                    goto try_rule_6;
                {
                    GenFrameRef(yyP260, yyP259);
                    WriteText(".");
                    WriteSym(yyP262);
                    WriteText("= (");
                    CCodeType(yyP264);
                    WriteText("**)");
                    CodeChannelElement(yyP261->ElementalExpr.Elemental, true);
                    WriteText(";");
                    NewLine();
                }
            }
            return;
        try_rule_6:;

            {
                GenFrameRef(yyP260, yyP259);
                WriteText(".");
                WriteSym(yyP262);
                WriteText("= (");
                CCodeType(yyP264);
                WriteText("*)");
                CodeElement(yyP261->ElementalExpr.Elemental, true);
                WriteText(";");
                NewLine();
            }
            return;
        }
    }
    {
        WNYI(yyP261, yyP261->Expr.Pos);
    }
    return;

    ;
}

static void GenFrameRef(tIdent yyP266, tSymbol yyP265)
{
    {
        tSymbol yyT;
        yyT = NoSymbol;
        if (yyP265 == yyT) {
            {
                WriteText("FP->");
                WriteId(yyP266);
            }
            return;
        }
    }
    {
        WriteText("FP->");
        WriteId(yyP266);
        WriteText("[");
        CodeSymRef(Symbol(yyP265).Kind, yyP265, false);
        WriteText("]");
    }
    return;

    ;
}

static void GenFuncCall(tTree yyP269, tTree yyP268, tTree yyP267)
{
    bool comma = false;
    {
        WriteSym(yyP268->FuncCall.Sym);
        WriteText("(");
        if (!((NeedsChain(yyP269))))
            goto try_rule_1;
        {
            WriteText("FP");
            CodeIndirect(yyP268->FuncCall.Sym, CurProc);
            comma = true;
            if (!((false)))
                goto try_rule_1;
        }
    }
    return;
try_rule_1:;

    if (yyP269->DefFunc.Formals->Kind == kAFormal) {
        {
            GenParams(yyP269->DefFunc.Formals, yyP268->FuncCall.ExprList, comma);
            comma = true;
            if (!((false)))
                goto try_rule_2;
        }
        return;
    try_rule_2:;
    }
    {
        if (!((IsMVFunction(yyP269) || IsSTVFunction(yyP269))))
            goto try_rule_3;
        {
            if (!((Tree_IsType(yyP267, kVal))))
                goto try_rule_3;
            {
                CONDWrite(comma, ",");
                WriteText("(");
                CCodeType(ExprType(yyP268));
                WriteText("*)");
                CodeSym(yyP267->Val.Sym);
                if (!((false)))
                    goto try_rule_3;
            }
        }
    }
    return;
try_rule_3:;

    {
        if (!((IsMVFunction(yyP269))))
            goto try_rule_4;
        {
            if (!((Tree_IsType(yyP267, kExprList))))
                goto try_rule_4;
            {
                CodeMVFParams(yyP267, comma, 0);
                if (!((false)))
                    goto try_rule_4;
            }
        }
    }
    return;
try_rule_4:;

    {
        WriteText(")");
    }
    return;

    ;
}

static void CodeMVFParams(tTree yyP272, bool yyP271, int yyP270)
{
    if (yyP272->Kind == kNoExpr) {
        return;
    }
    if (yyP272->Kind == kAnExpr) {
        if (yyP272->AnExpr.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(yyP272->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                {
                    if (!((TempRequired(yyP272))))
                        goto try_rule_2;
                    {
                        GenComma(yyP271);
                        CONDWrite(
                            IsScalarType(ElementType(yyP272->AnExpr.Expr->ElementalExpr.Elemental)),
                            "&");
                        WriteText("_TMP");
                        WriteInt(yyP270);
                        CodeMVFParams(yyP272->AnExpr.Next, true, yyP270 + 1);
                    }
                }
                return;
            try_rule_2:;

                {
                    GenComma(yyP271);
                    CodeElement(yyP272->AnExpr.Expr->ElementalExpr.Elemental, true);
                    CodeMVFParams(yyP272->AnExpr.Next, true, yyP270 + 1);
                }
                return;
            }
        }
    }
    PassFailed("CodeMVFParams");
    ;
}

static void CodeMVFTemps(tTree yyP274, int yyP273)
{
    if (yyP274->Kind == kNoExpr) {
        return;
    }
    if (yyP274->Kind == kAnExpr) {
        if (yyP274->AnExpr.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(yyP274->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                {
                    if (!((TempRequired(yyP274))))
                        goto try_rule_2;
                    {
                        CCodeType(ElementType(yyP274->AnExpr.Expr->ElementalExpr.Elemental));
                        WriteText(" _TMP");
                        WriteInt(yyP273);
                        CCodeTypeId(ElementType(yyP274->AnExpr.Expr->ElementalExpr.Elemental));
                        WriteText(";");
                        NewLine();
                        CodeMVFTemps(yyP274->AnExpr.Next, yyP273 + 1);
                    }
                }
                return;
            try_rule_2:;

                {
                    CodeMVFTemps(yyP274->AnExpr.Next, yyP273 + 1);
                }
                return;
            }
        }
    }
    PassFailed("CodeMVFTemps");
    ;
}

static void CodeMVFTempCopies(tTree yyP276, int yyP275)
{
    if (yyP276->Kind == kNoExpr) {
        return;
    }
    if (yyP276->Kind == kAnExpr) {
        if (yyP276->AnExpr.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(yyP276->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                {
                    if (!((TempRequired(yyP276))))
                        goto try_rule_2;
                    {
                        if (!((!IsScalarType(
                                ElementType(yyP276->AnExpr.Expr->ElementalExpr.Elemental)))))
                            goto try_rule_2;
                        {
                            WriteStr(ASSIGN);
                            WriteText("(");
                            CodeElement(yyP276->AnExpr.Expr->ElementalExpr.Elemental, true);
                            WriteText(", _TMP");
                            WriteInt(yyP275);
                            WriteText(",");
                            GenElementSize(
                                yyP276->AnExpr.Expr->ElementalExpr.Elemental,
                                ElementType(yyP276->AnExpr.Expr->ElementalExpr.Elemental));
                            WriteText(");");
                            NewLine();
                            CodeMVFTempCopies(yyP276->AnExpr.Next, yyP275 + 1);
                        }
                    }
                }
                return;
            try_rule_2:;

                {
                    if (!((TempRequired(yyP276))))
                        goto try_rule_3;
                    {
                        CodeElement(yyP276->AnExpr.Expr->ElementalExpr.Elemental, false);
                        WriteText(" = _TMP");
                        WriteInt(yyP275);
                        WriteText(";");
                        NewLine();
                        CodeMVFTempCopies(yyP276->AnExpr.Next, yyP275 + 1);
                    }
                }
                return;
            try_rule_3:;

                {
                    CodeMVFTempCopies(yyP276->AnExpr.Next, yyP275 + 1);
                }
                return;
            }
        }
    }
    PassFailed("CodeMVFTempCopies");
    ;
}

static void GenParams(tTree yyP279, tTree yyP278, bool yyP277)
{
    if (yyP278->Kind == kNoExpr) {
        return;
    }
    if (yyP279->Kind == kAFormal) {
        if (yyP278->Kind == kAnExpr) {
            {
                if (!((IsTimerType(yyP279->AFormal.Type))))
                    goto try_rule_2;
                {
                    GenParams(yyP279->AFormal.Next, yyP278->AnExpr.Next, yyP277);
                }
            }
            return;
        try_rule_2:;
        }
        if (Tree_IsType(yyP279->AFormal.Type, kArray)) {
            if (yyP278->Kind == kAnExpr) {
                {
                    GenArrayParams(yyP279->AFormal.Type, ExprType(yyP278->AnExpr.Expr),
                                   yyP278->AnExpr.Expr, yyP277);
                    GenParams(yyP279->AFormal.Next, yyP278->AnExpr.Next, true);
                }
                return;
            }
        }
        if (yyP279->AFormal.By->Kind == kByRef) {
            if (yyP278->Kind == kAnExpr) {
                if (yyP278->AnExpr.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP278->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                        {
                            if (!((IsChanType(
                                    ElementType(yyP278->AnExpr.Expr->ElementalExpr.Elemental)))))
                                goto try_rule_4;
                            {
                                GenComma(yyP277);
                                CodeChannelElement(yyP278->AnExpr.Expr->ElementalExpr.Elemental,
                                                   false);
                                GenParams(yyP279->AFormal.Next, yyP278->AnExpr.Next, true);
                            }
                        }
                        return;
                    try_rule_4:;

                        {
                            GenComma(yyP277);
                            CodeElement(yyP278->AnExpr.Expr->ElementalExpr.Elemental, true);
                            GenParams(yyP279->AFormal.Next, yyP278->AnExpr.Next, true);
                        }
                        return;
                    }
                }
            }
        }
        if (yyP279->AFormal.By->Kind == kByVal) {
            if (yyP278->Kind == kAnExpr) {
                {
                    GenComma(yyP277);
                    CodeExpr(yyP278->AnExpr.Expr);
                    GenParams(yyP279->AFormal.Next, yyP278->AnExpr.Next, true);
                }
                return;
            }
        }
    }
    PassFailed("GenParams");
    ;
}

static void GenArrayParams(tTree yyP283, tTree yyP282, tTree yyP281, bool yyP280)
{
    if (Tree_IsType(yyP283, kArray)) {
        if (yyP283->Array.Expr->Kind == kUnBound) {
            if (Tree_IsType(yyP282, kArray)) {
                if (yyP282->Array.Expr->Kind == kUnBound) {
                    if (yyP281->Kind == kElementalExpr) {
                        if (Tree_IsType(yyP281->ElementalExpr.Elemental, kElement)) {
                            {
                                GenComma(yyP280);
                                CodeSym(GetElementSymbol(yyP281->ElementalExpr.Elemental));
                                WriteStr(DIM);
                                WriteInt(TypeDepth(yyP282));
                                GenArrayParams(yyP283->Array.Type, yyP282->Array.Type, yyP281,
                                               true);
                            }
                            return;
                        }
                    }
                }
                {
                    GenComma(yyP280);
                    CodeExpr(yyP282->Array.Expr);
                    GenArrayParams(yyP283->Array.Type, yyP282->Array.Type, yyP281, true);
                }
                return;
            }
        }
        if (Tree_IsType(yyP282, kArray)) {
            {
                if (!((IsConstInt(yyP283->Array.Expr))))
                    goto try_rule_3;
                {
                    if (!((IsConstInt(yyP282->Array.Expr))))
                        goto try_rule_3;
                    {
                        GenArrayParams(yyP283->Array.Type, yyP282->Array.Type, yyP281, yyP280);
                    }
                }
            }
            return;
        try_rule_3:;

            if (yyP282->Array.Expr->Kind == kUnBound) {
                if (yyP281->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP281->ElementalExpr.Elemental, kElement)) {
                        {
                            GenArrayParams(yyP283->Array.Type, yyP282->Array.Type, yyP281, yyP280);
                        }
                        return;
                    }
                }
            }
            {
                GenArrayParams(yyP283->Array.Type, yyP282->Array.Type, yyP281, yyP280);
            }
            return;
        }
    }
    if (yyP281->Kind == kElementalExpr) {
        if (Tree_IsType(yyP281->ElementalExpr.Elemental, kElement)) {
            {
                if (!((IsChanType(yyP283))))
                    goto try_rule_6;
                {
                    GenComma(yyP280);
                    WriteText("(");
                    CCodeType(yyP283);
                    WriteText("**)");
                    CodeChannelElement(yyP281->ElementalExpr.Elemental, true);
                }
            }
            return;
        try_rule_6:;

            {
                GenComma(yyP280);
                WriteText("(");
                CCodeType(yyP283);
                WriteText("*)");
                CodeElement(yyP281->ElementalExpr.Elemental, true);
            }
            return;
        }
    }
    {
        WNYI(yyP281, yyP281->Expr.Pos);
    }
    return;

    ;
}

static void GenComma(bool yyP284)
{
    if (yyP284 == true) {
        {
            WriteText(",");
        }
        return;
    }
    return;

    ;
}

static void GenTimerInput(tTree yyP285)
{
    if (yyP285->Kind == kAnExpr) {
        {
            CodeExpr(yyP285->AnExpr.Expr);
            WriteText(" = ReadTimer();");
            NewLine();
        }
        return;
    }
    PassFailed("GenTimerInput");
    ;
}

/* Scalar channel copies must match the generated C representation. */
static int ChannelScalarSize(tTree type)
{
    if ((type->Kind == kInt || type->Kind == kUserInt) && !IS_Mode(xx16bitINT))
        return sizeof(void *);
    return PrimTypeSize(type);
}

static void GenInput(tTree yyP287, tTree T, tTree yyP286)
{
    int lab;
    if (yyP286->Kind == kNoExpr) {
        return;
    }
    if (yyP286->Kind == kAnExpr) {
        if (yyP286->AnExpr.Expr->Kind == kCountArray) {
            if (yyP286->AnExpr.Expr->CountArray.Length->Kind == kElementalExpr) {
                if (yyP286->AnExpr.Expr->CountArray.Expr->Kind == kElementalExpr) {
                    if (Tree_IsType(yyP286->AnExpr.Expr->CountArray.Expr->ElementalExpr.Elemental,
                                    kElement)) {
                        {
                            GenInputToExpr(yyP287, yyP286->AnExpr.Expr->CountArray.Length);
                            WriteStr(CHK);
                            WriteText("(");
                            CodeExpr(yyP286->AnExpr.Expr->CountArray.Length);
                            WriteText("<=");
                            CodeSizeOp(
                                yyP286->AnExpr.Expr->CountArray.Expr->ElementalExpr.Elemental,
                                ExprType(yyP286->AnExpr.Expr->CountArray.Expr));
                            WriteText(",");
                            WriteStr(MSG_CITL);
                            WriteText(");");
                            NewLine();
                            lab = NewLabel();
                            WriteText("INPUT");
                            WriteText("(");
                            CodeChannelElement(yyP287, false);
                            WriteText(",");
                            CodeElement(
                                yyP286->AnExpr.Expr->CountArray.Expr->ElementalExpr.Elemental,
                                true);
                            WriteText(",");
                            WriteText("(");
                            CodeExpr(yyP286->AnExpr.Expr->CountArray.Length);
                            WriteText(")*(");
                            GenArraySize(
                                GetElementSymbol(
                                    yyP286->AnExpr.Expr->CountArray.Expr->ElementalExpr.Elemental),
                                ExprType(yyP286->AnExpr.Expr->CountArray.Expr)->Array.Type);
                            WriteText("),");
                            WriteLabelValue(lab);
                            WriteText(");");
                            NewLine();
                            WriteLabel(lab);
                            GenInput(yyP287, T, yyP286->AnExpr.Next);
                        }
                        return;
                    }
                }
            }
        }
        {
            if (!((IsPrimType(ExprType(yyP286->AnExpr.Expr)))))
                goto try_rule_3;
            {
                GenInputToExpr(yyP287, yyP286->AnExpr.Expr);
                GenInput(yyP287, T, yyP286->AnExpr.Next);
            }
        }
        return;
    try_rule_3:;

        if (yyP286->AnExpr.Expr->Kind == kElementalExpr) {
            if (Tree_IsType(yyP286->AnExpr.Expr->ElementalExpr.Elemental, kElement)) {
                {
                    lab = NewLabel();
                    WriteText("INPUT");
                    WriteText("(");
                    CodeChannelElement(yyP287, false);
                    WriteText(",");
                    CodeElement(yyP286->AnExpr.Expr->ElementalExpr.Elemental, true);
                    WriteText(",");
                    GenElementSize(yyP286->AnExpr.Expr->ElementalExpr.Elemental,
                                   ExprType(yyP286->AnExpr.Expr));
                    WriteText(",");
                    WriteLabelValue(lab);
                    WriteText(");");
                    NewLine();
                    WriteLabel(lab);
                    GenInput(yyP287, T, yyP286->AnExpr.Next);
                }
                return;
            }
        }
    }
    {
        WNYI(yyP287, yyP287->Element.Pos);
    }
    return;

    ;
}

static void GenInputToExpr(tTree yyP289, tTree yyP288)
{
    int lab;
    if (yyP288->Kind == kElementalExpr) {
        if (Tree_IsType(yyP288->ElementalExpr.Elemental, kElement)) {
            {
                if (!((IsPrimType(ExprType(yyP288)))))
                    goto try_rule_1;
                {
                    lab = NewLabel();
                    WriteText("INPUT");
                    WriteInt(ChannelScalarSize(ExprType(yyP288)));
                    WriteText("(");
                    CodeChannelElement(yyP289, false);
                    WriteText(",");
                    CodeElement(yyP288->ElementalExpr.Elemental, true);
                    WriteText(",");
                    WriteLabelValue(lab);
                    WriteText(");");
                    NewLine();
                    WriteLabel(lab);
                }
            }
            return;
        try_rule_1:;
        }
    }
    PassFailed("GenInputToExpr");
    ;
}

static void GenOutput(tTree yyP292, tTree yyP291, tTree yyP290)
{
    if (yyP290->Kind == kNoExpr) {
        return;
    }
    if (yyP291->Kind == kNamed) {
        {
            if (!((Tree_IsType(SymbolKind(yyP291->Named.Sym), kDefSeqPro))))
                goto try_rule_2;
            {
                GenSeqProOutput(yyP292, SymbolKind(yyP291->Named.Sym)->DefSeqPro.SeqProList,
                                yyP290);
            }
        }
        return;
    try_rule_2:;

        if (yyP290->Kind == kAnExpr) {
            if (yyP290->AnExpr.Expr->Kind == kElementalExpr) {
                if (Tree_IsType(yyP290->AnExpr.Expr->ElementalExpr.Elemental, kIdentifier)) {
                    {
                        if (!((Tree_IsType(SymbolKind(yyP291->Named.Sym), kDefTagPro))))
                            goto try_rule_3;
                        {
                            GenSimpleOutputOfExpr(yyP292, yyP290->AnExpr.Expr,
                                                  ExprType(yyP290->AnExpr.Expr));
                            GenSeqProOutput(
                                yyP292,
                                SymbolKind(
                                    yyP290->AnExpr.Expr->ElementalExpr.Elemental->Identifier.Sym)
                                    ->ATagPro.SeqProList,
                                yyP290->AnExpr.Next);
                        }
                    }
                    return;
                try_rule_3:;
                }
            }
        }
    }
    if (yyP291->Kind == kAny) {
        if (yyP290->Kind == kAnExpr) {
            {
                GenSimpleOutput(yyP292, yyP291, yyP290->AnExpr.Expr);
                GenOutput(yyP292, yyP291, yyP290->AnExpr.Next);
            }
            return;
        }
        if (yyP290->Kind == kNoExpr) {
            return;
        }
    }
    if (yyP291->Kind == kSimple) {
        if (yyP290->Kind == kAnExpr) {
            if (yyP290->AnExpr.Next->Kind == kNoExpr) {
                {
                    GenSimpleOutput(yyP292, yyP291, yyP290->AnExpr.Expr);
                }
                return;
            }
        }
    }
    if (yyP291->Kind == kCounted) {
        if (yyP290->Kind == kAnExpr) {
            if (yyP290->AnExpr.Next->Kind == kNoExpr) {
                {
                    GenSimpleOutput(yyP292, yyP291, yyP290->AnExpr.Expr);
                }
                return;
            }
        }
    }
    if (yyP290->Kind == kAnExpr) {
        {
            WNYI(yyP290->AnExpr.Expr, yyP290->AnExpr.Expr->Expr.Pos);
        }
        return;
    }
    PassFailed("GenOutput");
    ;
}

static void GenSeqProOutput(tTree yyP295, tTree yyP294, tTree yyP293)
{
    if (yyP294->Kind == kASeqPro) {
        if (yyP293->Kind == kAnExpr) {
            {
                GenSimpleOutput(yyP295, yyP294->ASeqPro.Protocol, yyP293->AnExpr.Expr);
                GenSeqProOutput(yyP295, yyP294->ASeqPro.Next, yyP293->AnExpr.Next);
            }
            return;
        }
    }
    if (yyP294->Kind == kNoSeqPro) {
        if (yyP293->Kind == kNoExpr) {
            return;
        }
    }
    PassFailed("GenSeqProOutput");
    ;
}

static void GenSimpleOutput(tTree yyP298, tTree yyP297, tTree yyP296)
{
    int lab;
    if (yyP297->Kind == kCounted) {
        if (yyP296->Kind == kCountArray) {
            if (yyP296->CountArray.Expr->Kind == kElementalExpr) {
                if (Tree_IsType(yyP296->CountArray.Expr->ElementalExpr.Elemental, kElement)) {
                    {
                        GenSimpleOutputOfExpr(yyP298, yyP296->CountArray.Length,
                                              ExprType(yyP296->CountArray.Length));
                        lab = NewLabel();
                        WriteText("OUTPUT");
                        WriteText("(");
                        CodeChannelElement(yyP298, false);
                        WriteText(",");
                        CodeElement(yyP296->CountArray.Expr->ElementalExpr.Elemental, true);
                        WriteText(",");
                        WriteText("(");
                        CodeExpr(yyP296->CountArray.Length);
                        WriteText(")*(");
                        GenArraySize(
                            GetElementSymbol(yyP296->CountArray.Expr->ElementalExpr.Elemental),
                            ExprType(yyP296->CountArray.Expr)->Array.Type);
                        WriteText("),");
                        WriteLabelValue(lab);
                        WriteText(");");
                        NewLine();
                        WriteLabel(lab);
                    }
                    return;
                }
            }
        }
        if (yyP296->Kind == kElementalExpr) {
            if (Tree_IsType(yyP296->ElementalExpr.Elemental, kElement)) {
                {
                    lab = NewLabel();
                    WriteText("FP->_Header.Temp.V");
                    CCodeType(yyP297->Counted.Type);
                    WriteText(" = ");
                    CodeSizeOp(yyP296->ElementalExpr.Elemental, ExprType(yyP296));
                    WriteText(";");
                    NewLine();
                    WriteText("OUTPUT");
                    WriteInt(ChannelScalarSize(yyP297->Counted.Type));
                    WriteText("(");
                    CodeChannelElement(yyP298, false);
                    WriteText(",&FP->_Header.Temp.V");
                    CCodeType(yyP297->Counted.Type);
                    WriteText(",");
                    WriteLabelValue(lab);
                    WriteText(");");
                    NewLine();
                    WriteLabel(lab);
                    lab = NewLabel();
                    WriteText("OUTPUT");
                    WriteText("(");
                    CodeChannelElement(yyP298, false);
                    WriteText(",");
                    CodeElement(yyP296->ElementalExpr.Elemental, true);
                    WriteText(",");
                    GenElementSize(yyP296->ElementalExpr.Elemental, ExprType(yyP296));
                    WriteText("),");
                    WriteLabelValue(lab);
                    WriteText(");");
                    NewLine();
                    WriteLabel(lab);
                }
                return;
            }
        }
    }
    {
        if (!((IsPrimType(ExprType(yyP296)))))
            goto try_rule_3;
        {
            GenSimpleOutputOfExpr(yyP298, yyP296, ExprType(yyP296));
        }
    }
    return;
try_rule_3:;

    if (yyP296->Kind == kElementalExpr) {
        if (Tree_IsType(yyP296->ElementalExpr.Elemental, kElement)) {
            {
                lab = NewLabel();
                WriteText("OUTPUT");
                WriteText("(");
                CodeChannelElement(yyP298, false);
                WriteText(",");
                CodeElement(yyP296->ElementalExpr.Elemental, true);
                WriteText(",");
                GenElementSize(yyP296->ElementalExpr.Elemental, ExprType(yyP296));
                WriteText(",");
                WriteLabelValue(lab);
                WriteText(");");
                NewLine();
                WriteLabel(lab);
            }
            return;
        }
    }
    {
        WNYI(yyP296, yyP296->Expr.Pos);
    }
    return;

    ;
}

static void GenSimpleOutputOfExpr(tTree yyP301, tTree yyP300, tTree yyP299)
{
    int lab;
    {
        if (!((IsPrimType(ExprType(yyP300)))))
            goto try_rule_1;
        {
            if (!((IsConstExpr(yyP300))))
                goto try_rule_1;
            {
                lab = NewLabel();
                WriteText("FP->_Header.Temp.V");
                CCodeType(yyP299);
                WriteText(" = ");
                CodeExpr(yyP300);
                WriteText(";");
                NewLine();
                WriteText("OUTPUT");
                WriteInt(ChannelScalarSize(yyP299));
                WriteText("(");
                CodeChannelElement(yyP301, false);
                WriteText(",&FP->_Header.Temp.V");
                CCodeType(yyP299);
                WriteText(",");
                WriteLabelValue(lab);
                WriteText(");");
                NewLine();
                WriteLabel(lab);
            }
        }
    }
    return;
try_rule_1:;

    if (yyP300->Kind == kElementalExpr) {
        if (Tree_IsType(yyP300->ElementalExpr.Elemental, kElement)) {
            {
                if (!((IsPrimType(ExprType(yyP300)))))
                    goto try_rule_2;
                {
                    lab = NewLabel();
                    WriteText("OUTPUT");
                    WriteInt(ChannelScalarSize(yyP299));
                    WriteText("(");
                    CodeChannelElement(yyP301, false);
                    WriteText(",");
                    CodeElement(yyP300->ElementalExpr.Elemental, true);
                    WriteText(",");
                    WriteLabelValue(lab);
                    WriteText(");");
                    NewLine();
                    WriteLabel(lab);
                }
            }
            return;
        try_rule_2:;
        }
    }
    {
        if (!((IsPrimType(ExprType(yyP300)))))
            goto try_rule_3;
        {
            lab = NewLabel();
            WriteText("FP->_Header.Temp.V");
            CCodeType(yyP299);
            WriteText(" = ");
            CodeExpr(yyP300);
            WriteText(";");
            NewLine();
            WriteText("OUTPUT");
            WriteInt(ChannelScalarSize(yyP299));
            WriteText("(");
            CodeChannelElement(yyP301, false);
            WriteText(",&FP->_Header.Temp.V");
            CCodeType(yyP299);
            WriteText(",");
            WriteLabelValue(lab);
            WriteText(");");
            NewLine();
            WriteLabel(lab);
        }
    }
    return;
try_rule_3:;

    {
        WNYI(yyP300, yyP300->Expr.Pos);
    }
    return;

    ;
}

static void CodeElement(tTree yyP303, bool yyP302)
{
    tSymbol Sym;
    {
        if (!((IsChanType(ElementType(yyP303)))))
            goto try_rule_1;
        {
            Message("Unexpected channel element", xxError, yyP303->Element.Pos);
        }
    }
    return;
try_rule_1:;

    if (Tree_IsType(yyP303, kIdentifier)) {
        if (yyP302 == false) {
            {
                if (!((ConstFlag(yyP303->Element) && IsScalarType(ElementType(yyP303)))))
                    goto try_rule_2;
                {
                    CodeConstExpr(ElementType(yyP303), yyP303->Element.CV);
                }
            }
            return;
        try_rule_2:;
        }
        {
            if (!((Tree_IsType(SymbolType(yyP303->Identifier.Sym), kArray))))
                goto try_rule_3;
            {
                CodeSym(yyP303->Identifier.Sym);
            }
        }
        return;
    try_rule_3:;

        {
            if (!((Tree_IsType(SymbolType(yyP303->Identifier.Sym), kUserStructTypes))))
                goto try_rule_4;
            {
                CodeSym(yyP303->Identifier.Sym);
            }
        }
        return;
    try_rule_4:;

        {
            CodeSymRef(Symbol(yyP303->Identifier.Sym).Kind, yyP303->Identifier.Sym, yyP302);
        }
        return;
    }
    if (yyP303->Kind == kSubscript) {
        {
            if (!((!yyP302)))
                goto try_rule_6;
            {
                if (!((!Tree_IsType(ElementType(yyP303), kArray))))
                    goto try_rule_6;
                {
                    if (!((!Tree_IsType(ElementType(yyP303), kUserStructTypes))))
                        goto try_rule_6;
                    {
                        WriteText("*");
                        CodeElement(yyP303, true);
                    }
                }
            }
        }
        return;
    try_rule_6:;

        {
            Sym = GetElementSymbol(yyP303);
            WriteText("((");
            CCodeType(ElementType(yyP303));
            WriteText("*)(((BYTE*)");
            CodeSym(Sym);
            WriteText(")");
            GenArrayIndex(Sym, ElementType(yyP303), yyP303);
            WriteText("))");
        }
        return;
    }
    if (yyP303->Kind == kRange) {
        {
            Sym = GetElementSymbol(yyP303);
            WriteText("((");
            CCodeType(ElementType(yyP303));
            WriteText("*)(((BYTE*)");
            CodeSym(Sym);
            WriteText(")");
            GenArrayIndex(Sym, ElementType(yyP303)->Array.Type, yyP303);
            WriteText("))");
        }
        return;
    }
    {
        WNYI(yyP303, yyP303->Element.Pos);
    }
    return;

    ;
}

static void CodeChannelElement(tTree yyP305, bool yyP304)
{
    tSymbol Sym;
    {
        if (!((!IsChanType(ElementType(yyP305)))))
            goto try_rule_1;
        {
            Message("Expected channel element", xxError, yyP305->Element.Pos);
        }
    }
    return;
try_rule_1:;

    if (Tree_IsType(yyP305, kIdentifier)) {
        if (yyP304 == false) {
            {
                if (!((Tree_IsType(SymbolType(yyP305->Identifier.Sym), kArray))))
                    goto try_rule_2;
                {
                    Message("Can only take reference to channel arrays", xxError,
                            yyP305->Identifier.Pos);
                }
            }
            return;
        try_rule_2:;
        }
        if (yyP304 == true) {
            {
                if (!((Tree_IsType(SymbolType(yyP305->Identifier.Sym), kArray))))
                    goto try_rule_3;
                {
                    CodeSym(yyP305->Identifier.Sym);
                }
            }
            return;
        try_rule_3:;
        }
        if (yyP304 == true) {
            {
                WriteText("(&");
                CodeSym(yyP305->Identifier.Sym);
                WriteText(")");
            }
            return;
        }
        {
            CodeSym(yyP305->Identifier.Sym);
        }
        return;
    }
    if (yyP305->Kind == kSubscript) {
        if (yyP304 == false) {
            {
                if (!((!Tree_IsType(ElementType(yyP305), kArray))))
                    goto try_rule_6;
                {
                    Sym = GetElementSymbol(yyP305);
                    WriteText("*((");
                    CCodeType(ElementType(yyP305));
                    WriteText("**)(((BYTE*)");
                    CodeSym(Sym);
                    WriteText(")");
                    GenArrayIndex(Sym, ElementType(yyP305), yyP305);
                    WriteText("))");
                }
            }
            return;
        try_rule_6:;
        }
        {
            Sym = GetElementSymbol(yyP305);
            WriteText("((");
            CCodeType(ElementType(yyP305));
            WriteText("**)(((BYTE*)");
            CodeSym(Sym);
            WriteText(")");
            GenArrayIndex(Sym, ElementType(yyP305), yyP305);
            WriteText("))");
        }
        return;
    }
    if (yyP305->Kind == kRange) {
        if (yyP304 == true) {
            {
                Sym = GetElementSymbol(yyP305);
                WriteText("((");
                CCodeType(ElementType(yyP305));
                WriteText("**)(((BYTE*)");
                CodeSym(Sym);
                WriteText(")");
                GenArrayIndex(Sym, ElementType(yyP305)->Array.Type, yyP305);
                WriteText("))");
            }
            return;
        }
        {
            Message("Can only take reference to channel arrays", xxError, yyP305->Range.Pos);
        }
        return;
    }
    {
        WNYI(yyP305, yyP305->Element.Pos);
    }
    return;

    ;
}

static void GenArrayIndex(tSymbol yyP308, tTree yyP307, tTree yyP306)
{
    if (yyP306->Kind == kSubscript) {
        {
            if (!((Tree_IsType(ElementType(yyP306->Subscript.Next), kUserStructTypes))))
                goto try_rule_1;
            {
                WriteText("+");
                WriteInt(
                    GetFieldOffset(ElementType(yyP306->Subscript.Next), yyP306->Subscript.Expr));
                GenArrayIndex(yyP308, yyP307, yyP306->Subscript.Next);
            }
        }
        return;
    try_rule_1:;

        {
            WriteText("+(");
            CodeChkExpr(DoBndChk(yyP306),
                        (Tree_IsType(ElementType(yyP306->Subscript.Next)->Array.Expr, kUnBound)),
                        yyP306->Subscript.Expr, yyP308, ElementType(yyP306->Subscript.Next));
            WriteText("*");
            GenArraySize(yyP308, ElementType(yyP306));
            WriteText(")");
            GenArrayIndex(yyP308, yyP307, yyP306->Subscript.Next);
        }
        return;
    }
    if (yyP306->Kind == kRange) {
        {
            WriteText("+(");
            WriteText("(");
            CodeChkUBExpr(DoUprBndChk(yyP306),
                          (Tree_IsType(ElementType(yyP306->Range.Next)->Array.Expr, kUnBound)),
                          yyP306->Range.From, yyP306->Range.For, yyP308,
                          ElementType(yyP306->Range.Next));
            CodeChkLBExpr(DoLwrBndChk(yyP306), yyP306->Range.From);
            WriteText(")");
            WriteText("*");
            GenArraySize(yyP308, ElementType(yyP306)->Array.Type);
            WriteText(")");
            GenArrayIndex(yyP308, yyP307, yyP306->Range.Next);
        }
        return;
    }
    if (Tree_IsType(yyP306, kIdentifier)) {
        return;
    }
    PassFailed("GenArrayIndex");
    ;
}

static void GenElementSize(tTree yyP310, tTree yyP309)
{
    if (yyP310->Kind == kRange) {
        if (Tree_IsType(yyP309, kArray)) {
            {
                WriteText("(");
                CodeExpr(yyP310->Range.For);
                WriteText("*");
                GenArraySize(GetElementSymbol(yyP310), yyP309->Array.Type);
                WriteText(")");
            }
            return;
        }
    }
    {
        GenArraySize(GetElementSymbol(yyP310), yyP309);
    }
    return;

    ;
}

static void GenArraySize(tSymbol yyP312, tTree yyP311)
{
    if (Tree_IsType(yyP311, kArray)) {
        {
            if (!((!IsConstExpr(yyP311->Array.Expr))))
                goto try_rule_1;
            {
                WriteText("(");
                CodeSym(yyP312);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP311));
                WriteText("*");
                GenArraySize(yyP312, yyP311->Array.Type);
                WriteText(")");
            }
        }
        return;
    try_rule_1:;

        {
            WriteText("(");
            CodeExpr(yyP311->Array.Expr);
            WriteText("*");
            GenArraySize(yyP312, yyP311->Array.Type);
            WriteText(")");
        }
        return;
    }
    if (Tree_IsType(yyP311, kUserStructTypes)) {
        {
            WriteInt(CalcTypeSize(yyP311));
        }
        return;
    }
    {
        if (!((IsChanType(yyP311))))
            goto try_rule_4;
        {
            WriteText("sizeof(");
            CCodeType(yyP311);
            WriteText(" *)");
        }
    }
    return;
try_rule_4:;

    {
        WriteText("sizeof(");
        CCodeType(yyP311);
        WriteText(")");
    }
    return;

    ;
}

static void CodeChkExpr(bool yyP317, bool yyP316, tTree yyP315, tSymbol yyP314, tTree yyP313)
{
    if (yyP317 == true) {
        if (yyP316 == true) {
            {
                WriteStr(RNGCHK);
                WriteText("(");
                CodeExpr(yyP315);
                WriteText(",");
                CodeSym(yyP314);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP313));
                WriteText(")");
            }
            return;
        }
    }
    if (yyP317 == true) {
        if (Tree_IsType(yyP313, kArray)) {
            {
                WriteStr(RNGCHK);
                WriteText("(");
                CodeExpr(yyP315);
                WriteText(",");
                CodeExpr(yyP313->Array.Expr);
                WriteText(")");
            }
            return;
        }
    }
    {
        CodeExpr(yyP315);
    }
    return;

    ;
}

static void CodeChkUBExpr(bool yyP323, bool yyP322, tTree yyP321, tTree yyP320, tSymbol yyP319,
                          tTree yyP318)
{
    if (yyP323 == true) {
        if (yyP322 == true) {
            if (Tree_IsType(yyP318, kArray)) {
                {
                    WriteStr(RNGCHKUB);
                    WriteText("(");
                    CodeExpr(yyP321);
                    WriteText(",");
                    CodeExpr(yyP320);
                    WriteText(",");
                    CodeSym(yyP319);
                    WriteStr(DIM);
                    WriteInt(TypeDepth(yyP318));
                    WriteText("),");
                }
                return;
            }
        }
    }
    if (yyP323 == true) {
        if (Tree_IsType(yyP318, kArray)) {
            {
                WriteStr(RNGCHKUB);
                WriteText("(");
                CodeExpr(yyP321);
                WriteText(",");
                CodeExpr(yyP320);
                WriteText(",");
                CodeExpr(yyP318->Array.Expr);
                WriteText("),");
            }
            return;
        }
    }
    return;

    ;
}

static void CodeChkLBExpr(bool yyP325, tTree yyP324)
{
    if (yyP325 == true) {
        {
            WriteStr(RNGCHKLB);
            WriteText("(");
            CodeExpr(yyP324);
            WriteText(")");
        }
        return;
    }
    {
        CodeExpr(yyP324);
    }
    return;

    ;
}

static tSymbol GetElementSymbol(tTree yyP326)
{
    if (Tree_IsType(yyP326, kIdentifier)) {
        return yyP326->Identifier.Sym;
    }
    if (yyP326->Kind == kSubscript) {
        return GetElementSymbol(yyP326->Subscript.Next);
    }
    if (yyP326->Kind == kRange) {
        return GetElementSymbol(yyP326->Range.Next);
    }
    PassFailed("GetElementSymbol");
}

void CodeSymRef(tTree yyP329, tSymbol yyP328, bool yyP327)
{

    switch (yyP329->Kind) {
    case kAFormal:
        if (yyP329->AFormal.By->Kind == kByRef) {
            if (yyP327 == true) {
                {
                    CodeSym(yyP328);
                }
                return;
            }
            {
                WriteText("*");
                CodeSym(yyP328);
            }
            return;
        }
        if (yyP329->AFormal.By->Kind == kByVal) {
            if (yyP327 == true) {
                {
                    WriteText("&");
                    CodeSym(yyP328);
                }
                return;
            }
            {
                CodeSym(yyP328);
            }
            return;
        }
        break;
    case kAnId:
        if (yyP327 == true) {
            {
                WriteText("&");
                CodeSym(yyP328);
            }
            return;
        }
        {
            CodeSym(yyP328);
        }
        return;

    case kReplicator:
        if (yyP327 == true) {
            {
                WriteText("&");
                CodeSym(yyP328);
            }
            return;
        }
        {
            CodeSym(yyP328);
        }
        return;

    case kIs:
        if (yyP327 == true) {
            {
                if (!((IsScalarType(SymbolType(yyP328)))))
                    goto try_rule_9;
                {
                    WriteText("&");
                    CodeSym(yyP328);
                }
            }
            return;
        try_rule_9:;
        }
        {
            if (!((IsScalarType(SymbolType(yyP328)))))
                goto try_rule_10;
            {
                CodeSym(yyP328);
            }
        }
        return;
    try_rule_10:;

        if (yyP327 == true) {
            {
                CodeSym(yyP328);
            }
            return;
        }
        {
            WriteText("*");
            CodeSym(yyP328);
        }
        return;

    case kRetypes:
    case kReshapes:
        if (yyP327 == true) {
            {
                if (!((IsScalarType(yyP329->Retypes.Type))))
                    goto try_rule_13;
                {
                    WriteText("&");
                    CodeSym(yyP328);
                }
            }
            return;
        try_rule_13:;
        }
        {
            if (!((IsScalarType(yyP329->Retypes.Type))))
                goto try_rule_14;
            {
                CodeSym(yyP328);
            }
        }
        return;
    try_rule_14:;

        if (yyP327 == true) {
            {
                CodeSym(yyP328);
            }
            return;
        }
        {
            WriteText("*");
            CodeSym(yyP328);
        }
        return;

    case kVal:
        if (yyP327 == true) {
            {
                if (!((IsScalarType(SymbolType(yyP328)))))
                    goto try_rule_17;
                {
                    WriteText("&");
                    CodeSym(yyP328);
                }
            }
            return;
        try_rule_17:;
        }
        {
            if (!((IsScalarType(SymbolType(yyP328)))))
                goto try_rule_18;
            {
                CodeSym(yyP328);
            }
        }
        return;
    try_rule_18:;

        if (yyP327 == true) {
            {
                CodeSym(yyP328);
            }
            return;
        }
        {
            WriteText("*");
            CodeSym(yyP328);
        }
        return;

    case kValRetypes:
    case kValReshapes:
        if (yyP327 == true) {
            {
                if (!((IsScalarType(yyP329->ValRetypes.Type))))
                    goto try_rule_21;
                {
                    WriteText("&");
                    CodeSym(yyP328);
                }
            }
            return;
        try_rule_21:;
        }
        {
            if (!((IsScalarType(yyP329->ValRetypes.Type))))
                goto try_rule_22;
            {
                CodeSym(yyP328);
            }
        }
        return;
    try_rule_22:;

        if (yyP327 == true) {
            {
                CodeSym(yyP328);
            }
            return;
        }
        {
            WriteText("*");
            CodeSym(yyP328);
        }
        return;
    }

    if (Tree_IsType(yyP329, kSpec)) {
        {
            WNYI(yyP329, yyP329->Spec.Pos);
        }
        return;
    }
    PassFailed("CodeSymRef");
    ;
}

static void CodeSym(tSymbol yyP330)
{
    {
        if (!((Symbol(yyP330).Depth == 0)))
            goto try_rule_1;
        {
            WriteStaticSym(yyP330);
        }
    }
    return;
try_rule_1:;

    {
        if (!((IsLocal(yyP330))))
            goto try_rule_2;
        {
            WriteSym(yyP330);
        }
    }
    return;
try_rule_2:;

    {
        WriteText("FP");
        CodeIndirect(yyP330, CurProc);
        WriteText("->");
        WriteSym(yyP330);
    }
    return;

    ;
}

static void CodeIndirect(tSymbol yyP332, tTree yyP331)
{
    if (Tree_IsType(yyP331, kDefProc)) {
        {
            if (!((Symbol(yyP332).Depth <= Symbol(yyP331->DefProc.Sym).Depth)))
                goto try_rule_1;
            {
                WriteText("->Chain");
                CodeIndirect(yyP332, Symbol(yyP331->DefProc.Parent).Kind);
            }
        }
        return;
    try_rule_1:;
    }
    if (Tree_IsType(yyP331, kDefFunc)) {
        {
            if (!((Symbol(yyP332).Depth <= Symbol(yyP331->DefFunc.Sym).Depth)))
                goto try_rule_2;
            {
                WriteText("->Chain");
                CodeIndirect(yyP332, Symbol(yyP331->DefFunc.Parent).Kind);
            }
        }
        return;
    try_rule_2:;
    }
    return;

    ;
}

static void CCodeTypeName(tTree yyP334, bool yyP333)
{
    if (yyP333 == true) {
        {
            if (!((IsChanType(yyP334))))
                goto try_rule_1;
            {
                WriteText("(");
                CCodeType(yyP334);
                WriteText("**)");
            }
        }
        return;
    try_rule_1:;
    }
    {
        if (!((IsChanType(yyP334))))
            goto try_rule_2;
        {
            WriteText("(");
            CCodeType(yyP334);
            WriteText("*)");
        }
    }
    return;
try_rule_2:;

    if (yyP333 == true) {
        {
            WriteText("(");
            CCodeType(yyP334);
            WriteText("*)");
        }
        return;
    }
    {
        WriteText("(");
        CCodeType(yyP334);
        WriteText(")");
    }
    return;

    ;
}

static void CCodeType(tTree yyP335)
{

    switch (yyP335->Kind) {
    case kInt:
    case kUserInt: {
        WriteText("INT");
    }
        return;

    case kInt64:
    case kUserInt64: {
        WriteText("INT64");
    }
        return;

    case kInt32:
    case kUserInt32: {
        WriteText("INT32");
    }
        return;

    case kInt16:
    case kUserInt16: {
        WriteText("INT16");
    }
        return;

    case kReal32:
    case kUserReal32: {
        WriteText("REAL32");
    }
        return;

    case kReal64:
    case kUserReal64: {
        WriteText("REAL64");
    }
        return;

    case kBool:
    case kUserBool: {
        WriteText("BOOL");
    }
        return;

    case kByte:
    case kUserByte: {
        WriteText("BYTE");
    }
        return;

    case kArray:
    case kUserArray: {
        CCodeType(yyP335->Array.Type);
    }
        return;

    case kUserStructTypes:
    case kUserDataTypes:
    case kUserRecord:
    case kUserPackedRecord:
    case kUserUnion:
    case kUserChanRecord: {
        WriteText("USER");
    }
        return;

    case kChan: {
        WriteText("CHAN");
    }
        return;
    }

    PassFailed("CCodeType");
    ;
}

static void CCodeTypeId(tTree yyP336)
{
    if (Tree_IsType(yyP336, kArray)) {
        {
            WriteText("[");
            CodeExpr(yyP336->Array.Expr);
            WriteText("]");
            CCodeTypeId(yyP336->Array.Type);
        }
        return;
    }
    if (Tree_IsType(yyP336, kUserStructTypes)) {
        {
            WriteText("[SIZEUSER(");
            WriteInt(CalcTypeSize(yyP336));
            WriteText(")]");
        }
        return;
    }
    return;

    ;
}

static void CCodeTypeIdChkConst(tTree yyP338, tPosition yyP337)
{
    if (Tree_IsType(yyP338, kArray)) {
        {
            if (!((!IsConstInt(yyP338->Array.Expr))))
                goto try_rule_1;
            {
                WriteText("[]");
                CCodeTypeId(yyP338->Array.Type);
                Message("Implementation restriction: arrays may not be unknown size", xxError,
                        yyP337);
            }
        }
        return;
    try_rule_1:;

        {
            WriteText("[");
            CodeExpr(yyP338->Array.Expr);
            WriteText("]");
            CCodeTypeId(yyP338->Array.Type);
        }
        return;
    }
    if (Tree_IsType(yyP338, kUserStructTypes)) {
        {
            WriteText("[SIZEUSER(");
            WriteInt(CalcTypeSize(yyP338));
            WriteText(")]");
        }
        return;
    }
    PassFailed("CCodeTypeIdChkConst");
    ;
}

void OccCodeType(tTree yyP339)
{
    if (yyP339 == NULL) {
        return;
    }

    switch (yyP339->Kind) {
    case kAType:
        if (yyP339->AType.Next->Kind == kNoType) {
            {
                OccCodeType(yyP339->AType.Type);
            }
            return;
        }
        {
            OccCodeType(yyP339->AType.Type);
            WriteText(",");
            OccCodeType(yyP339->AType.Next);
        }
        return;

    case kUserArray: {
        WriteOccSym(yyP339->UserArray.Sym);
    }
        return;

    case kUserInt: {
        WriteOccSym(yyP339->UserInt.Sym);
    }
        return;

    case kUserInt16: {
        WriteOccSym(yyP339->UserInt16.Sym);
    }
        return;

    case kUserInt32: {
        WriteOccSym(yyP339->UserInt32.Sym);
    }
        return;

    case kUserInt64: {
        WriteOccSym(yyP339->UserInt64.Sym);
    }
        return;

    case kUserReal32: {
        WriteOccSym(yyP339->UserReal32.Sym);
    }
        return;

    case kUserReal64: {
        WriteOccSym(yyP339->UserReal64.Sym);
    }
        return;

    case kUserByte: {
        WriteOccSym(yyP339->UserByte.Sym);
    }
        return;

    case kUserBool: {
        WriteOccSym(yyP339->UserBool.Sym);
    }
        return;

    case kUserStructTypes:
    case kUserDataTypes:
    case kUserRecord:
    case kUserPackedRecord:
    case kUserUnion:
    case kUserChanRecord: {
        WriteOccSym(yyP339->UserStructTypes.Sym);
    }
        return;

    case kInt: {
        WriteText("INT");
    }
        return;

    case kInt16: {
        WriteText("INT16");
    }
        return;

    case kInt32: {
        WriteText("INT32");
    }
        return;

    case kInt64: {
        WriteText("INT64");
    }
        return;

    case kReal32: {
        WriteText("REAL32");
    }
        return;

    case kReal64: {
        WriteText("REAL64");
    }
        return;

    case kBool: {
        WriteText("BOOL");
    }
        return;

    case kByte: {
        WriteText("BYTE");
    }
        return;

    case kArray: {
        if (!((IsConstInt(yyP339->Array.Expr))))
            goto try_rule_22;
        {
            WriteText("[");
            WriteInt(ValConstInt(yyP339->Array.Expr));
            WriteText("]");
            OccCodeType(yyP339->Array.Type);
        }
    }
        return;
    try_rule_22:;

        {
            WriteText("[]");
            OccCodeType(yyP339->Array.Type);
        }
        return;

    case kChan: {
        WriteText("CHAN OF ");
        OccCodeProtocol(yyP339->Chan.Protocol);
    }
        return;

    case kTimer: {
        WriteText("TIMER");
    }
        return;
    }

    PassFailed("OccCodeType");
    ;
}

static void OccCodeProtocol(tTree yyP340)
{
    if (yyP340->Kind == kAny) {
        {
            WriteText("ANY");
        }
        return;
    }
    if (yyP340->Kind == kNamed) {
        {
            WriteOccSym(yyP340->Named.Sym);
        }
        return;
    }
    if (yyP340->Kind == kSimple) {
        {
            OccCodeType(yyP340->Simple.Type);
        }
        return;
    }
    if (yyP340->Kind == kCounted) {
        {
            OccCodeType(yyP340->Counted.Length);
            WriteText(":: ");
            OccCodeType(yyP340->Counted.Type);
        }
        return;
    }
    PassFailed("OccCodeProtocol");
    ;
}

static void CodeOp(tTree yyP341)
{

    switch (yyP341->Kind) {
    case kLess: {
        WriteText(" < ");
    }
        return;

    case kGreater: {
        WriteText(" > ");
    }
        return;

    case kLessEqual: {
        WriteText(" <= ");
    }
        return;

    case kGreaterEqual: {
        WriteText(" >= ");
    }
        return;

    case kEqual: {
        WriteText(" == ");
    }
        return;

    case kNotEqual: {
        WriteText(" != ");
    }
        return;

    case kAdd: {
        WriteText(" + ");
    }
        return;

    case kSubtract: {
        WriteText(" - ");
    }
        return;

    case kMultiply: {
        WriteText(" * ");
    }
        return;

    case kDivide: {
        WriteText(" / ");
    }
        return;

    case kRem: {
        WriteText(" % ");
    }
        return;

    case kBitAnd: {
        WriteText(" & ");
    }
        return;

    case kBitOr: {
        WriteText(" | ");
    }
        return;

    case kBitEor: {
        WriteText(" ^ ");
    }
        return;

    case kBitNot: {
        WriteText(" ~ ");
    }
        return;

    case kSize: {
        WriteText(" sizeof ");
    }
        return;

    case kPlus: {
        WriteText(" + ");
    }
        return;

    case kMinus: {
        WriteText(" - ");
    }
        return;

    case kTimes: {
        WriteText(" * ");
    }
        return;

    case kAnd: {
        WriteText(" && ");
    }
        return;

    case kOr: {
        WriteText(" || ");
    }
        return;

    case kNot: {
        WriteText(" ! ");
    }
        return;
    }

    PassFailed("CodeOp");
    ;
}

static int PrimTypeSize(tTree yyP342)
{

    switch (yyP342->Kind) {
    case kUserRecord:
        return CalcTypeSize(yyP342);

    case kInt:
    case kUserInt:
        return (IS_Mode(xx16bitINT)) ? 2 : 4;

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

    case kByte:
    case kUserByte:
        return 1;

    case kBool:
    case kUserBool:
        return 1;
    }

    PassFailed("PrimTypeSize");
}

static tTree GetPrimType(tTree yyP343)
{
    if (Tree_IsType(yyP343, kArray)) {
        return GetPrimType(yyP343->Array.Type);
    }
    return yyP343;
}

static bool IsPrimType(tTree yyP344)
{
    if (Tree_IsType(yyP344, kPrimitive)) {
        return true;
    }
    return false;
}

static bool IsTimer(tTree yyP345)
{
    if (Tree_IsType(yyP345, kIdentifier)) {
        return Tree_IsType(SymbolType(yyP345->Identifier.Sym), kTimer);
    }
    if (yyP345->Kind == kSubscript) {
        return IsTimer(yyP345->Subscript.Next);
    }
    if (yyP345->Kind == kRange) {
        return IsTimer(yyP345->Range.Next);
    }
    PassFailed("IsTimer");
}

static bool IsAtomicProcess(tTree yyP346)
{
    return (yyP346->Process.ATOMIC || IS_Mode(xxPrettyC));
}

bool IsAtomicProc(tTree yyP347)
{
    if (yyP347->Kind == kPrototypeProc) {
        {
            if (!((yyP347->PrototypeProc.Lang != xxOccam)))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;
    }
    if (Tree_IsType(yyP347, kDefProc)) {
        {
            if (!((yyP347->DefProc.ATOMIC || IS_Mode(xxPrettyC))))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;
    }
    if (Tree_IsType(yyP347, kDefAFunc)) {
        return true;
    }
    return false;
}

bool IsParProc(tTree yyP348)
{
    if (Tree_IsType(yyP348, kDefProc)) {
        {
            if (!((yyP348->DefProc.isPar ||
                   (yyP348->DefProc.Sym == TreeRoot->Start.OuterProc && !IS_Mode(xxLibrary)))))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;
    }
    return false;
}

bool IsPrototype(tTree yyP349)
{
    if (yyP349->Kind == kPrototypeProc) {
        return true;
    }
    if (yyP349->Kind == kPrototypeFunc) {
        return true;
    }
    return false;
}

static bool IsBoundedType(tTree yyP350)
{
    if (Tree_IsType(yyP350, kArray)) {
        if (yyP350->Array.Expr->Kind == kUnBound) {
            return false;
        }
        return IsBoundedType(yyP350->Array.Type);
    }
    return true;
}

static bool IsByteArray(tTree yyP351)
{
    if (Tree_IsType(yyP351, kArray)) {
        if (Tree_IsType(yyP351->Array.Type, kByte)) {
            return true;
        }
        {
            if (!((IsByteArray(yyP351->Array.Type))))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;
    }
    return false;
}

static int CountArrayDims(tTree yyP352)
{
    if (Tree_IsType(yyP352, kArray)) {
        return 1 + CountArrayDims(yyP352->Array.Type);
    }
    return 0;
}

tTree GenOccPrototypes(tTree yyP353)
{
    if (yyP353->Kind == kStart) {
        return NoTree;
    }
    if (yyP353->Kind == kPrototypeProc) {
        return yyP353->PrototypeProc.CGNext;
    }
    if (yyP353->Kind == kPrototypeFunc) {
        return yyP353->PrototypeFunc.CGNext;
    }
    if (Tree_IsType(yyP353, kDefProc)) {
        {
            if (!((IsTopLevel(yyP353->DefProc.Sym))))
                goto try_rule_4;
            {
                if (!(IsAtomicProc(yyP353)))
                    goto try_rule_4;
                {
                    if (!((!IsInlined(yyP353))))
                        goto try_rule_4;
                    {
                        WriteText("EXTERN_ATOMIC PROC ");
                        WriteOccSym(yyP353->DefProc.Sym);
                        WriteText("(");
                        GenOccPrototypeFormals(yyP353->DefProc.Formals);
                        WriteText(") : ");
                        WriteStr(outname);
                        NewLine();
                    }
                }
            }
        }
        return yyP353->DefProc.CGNext;
    try_rule_4:;

        {
            if (!((IsTopLevel(yyP353->DefProc.Sym))))
                goto try_rule_5;
            {
                if (!((!IsInlined(yyP353))))
                    goto try_rule_5;
                {
                    WriteText("EXTERN_OCCAM PROC ");
                    WriteOccSym(yyP353->DefProc.Sym);
                    WriteText("(");
                    GenOccPrototypeFormals(yyP353->DefProc.Formals);
                    WriteText(") : ");
                    WriteStr(outname);
                    NewLine();
                }
            }
        }
        return yyP353->DefProc.CGNext;
    try_rule_5:;

        return yyP353->DefProc.CGNext;
    }
    if (Tree_IsType(yyP353, kDefAFunc)) {
        {
            if (!((IsTopLevel(yyP353->DefAFunc.Sym))))
                goto try_rule_7;
            {
                if (!((!IsInlined(yyP353))))
                    goto try_rule_7;
                {
                    WriteText("EXTERN_ATOMIC ");
                    OccCodeType(yyP353->DefAFunc.TypeList);
                    WriteText(" FUNCTION ");
                    WriteOccSym(yyP353->DefAFunc.Sym);
                    WriteText("(");
                    GenOccPrototypeFormals(yyP353->DefAFunc.Formals);
                    WriteText(") : ");
                    WriteStr(outname);
                    NewLine();
                }
            }
        }
        return yyP353->DefAFunc.CGNext;
    try_rule_7:;

        return yyP353->DefAFunc.CGNext;
    }
    if (yyP353->Kind == kHCode) {
        return yyP353->HCode.CGNext;
    }
    PassFailed("GenOccPrototypes");
}

static void GenOccPrototypeFormals(tTree yyP354)
{
    if (yyP354->Kind == kAFormal) {
        if (Tree_IsType(yyP354->AFormal.Next, kNoFormal)) {
            {
                if (!((yyP354->AFormal.U == xxOutput)))
                    goto try_rule_1;
                {
                    OccCodeType(SymbolType(yyP354->AFormal.Sym));
                    WriteText(" out");
                }
            }
            return;
        try_rule_1:;

            {
                if (!((yyP354->AFormal.U == xxInput)))
                    goto try_rule_2;
                {
                    OccCodeType(SymbolType(yyP354->AFormal.Sym));
                    WriteText(" in");
                }
            }
            return;
        try_rule_2:;

            if (yyP354->AFormal.By->Kind == kByRef) {
                {
                    OccCodeType(SymbolType(yyP354->AFormal.Sym));
                }
                return;
            }
            if (yyP354->AFormal.By->Kind == kByVal) {
                {
                    WriteText("VAL ");
                    OccCodeType(SymbolType(yyP354->AFormal.Sym));
                }
                return;
            }
        }
        {
            if (!((yyP354->AFormal.U == xxOutput)))
                goto try_rule_5;
            {
                OccCodeType(SymbolType(yyP354->AFormal.Sym));
                WriteText(" out,");
                GenOccPrototypeFormals(yyP354->AFormal.Next);
            }
        }
        return;
    try_rule_5:;

        {
            if (!((yyP354->AFormal.U == xxInput)))
                goto try_rule_6;
            {
                OccCodeType(SymbolType(yyP354->AFormal.Sym));
                WriteText(" in,");
                GenOccPrototypeFormals(yyP354->AFormal.Next);
            }
        }
        return;
    try_rule_6:;

        if (yyP354->AFormal.By->Kind == kByRef) {
            {
                OccCodeType(SymbolType(yyP354->AFormal.Sym));
                WriteText(",");
                GenOccPrototypeFormals(yyP354->AFormal.Next);
            }
            return;
        }
        if (yyP354->AFormal.By->Kind == kByVal) {
            {
                WriteText("VAL ");
                OccCodeType(SymbolType(yyP354->AFormal.Sym));
                WriteText(",");
                GenOccPrototypeFormals(yyP354->AFormal.Next);
            }
            return;
        }
    }
    if (Tree_IsType(yyP354, kNoFormal)) {
        return;
    }
    PassFailed("GenOccPrototypeFormals");
    ;
}

tTree GenCPrototype(tTree yyP355)
{
    if (yyP355->Kind == kStart) {
        return NoTree;
    }
    if (yyP355->Kind == kPrototypeProc) {
        return yyP355->PrototypeProc.CGNext;
    }
    if (yyP355->Kind == kPrototypeFunc) {
        return yyP355->PrototypeFunc.CGNext;
    }
    if (Tree_IsType(yyP355, kDefFunc)) {
        {
            if (!((IsTopLevel(yyP355->DefFunc.Sym))))
                goto try_rule_4;
            {
                if (!((!IsInlined(yyP355))))
                    goto try_rule_4;
                {
                    WriteText("{\"");
                    GenFuncHead(yyP355);
                    WriteText(";\",NULL,0},");
                    NewLine();
                }
            }
        }
        return yyP355->DefFunc.CGNext;
    try_rule_4:;
    }
    if (Tree_IsType(yyP355, kDefProc)) {
        {
            if (!((IsTopLevel(yyP355->DefProc.Sym))))
                goto try_rule_5;
            {
                if (!((IsAtomicProc(yyP355))))
                    goto try_rule_5;
                {
                    if (!((!IsInlined(yyP355))))
                        goto try_rule_5;
                    {
                        WriteText("{\"");
                        GenProcHead(yyP355);
                        WriteText(";\",NULL,0},");
                        NewLine();
                    }
                }
            }
        }
        return yyP355->DefProc.CGNext;
    try_rule_5:;

        {
            if (!((IsTopLevel(yyP355->DefProc.Sym))))
                goto try_rule_6;
            {
                if (!((!IsInlined(yyP355))))
                    goto try_rule_6;
                {
                    WriteText("{\"");
                    GenProcHead(yyP355);
                    WriteText(";\",\"");
                    WriteSym(yyP355->DefProc.Sym);
                    WriteText("\",sizeof(tSF_");
                    WriteSym(yyP355->DefProc.Sym);
                    WriteText(")},");
                    NewLine();
                }
            }
        }
        return yyP355->DefProc.CGNext;
    try_rule_6:;

        return yyP355->DefProc.CGNext;
    }
    if (Tree_IsType(yyP355, kDefAFunc)) {
        return yyP355->DefAFunc.CGNext;
    }
    if (yyP355->Kind == kHCode) {
        return yyP355->HCode.CGNext;
    }
    PassFailed("GenCPrototype");
}

tTree GenCGDebug(tTree yyP356)
{
    if (yyP356->Kind == kStart) {
        return NoTree;
    }
    if (Tree_IsType(yyP356, kDefFunc)) {
        {
            WriteText("FUNC ");
            WriteSym(yyP356->DefFunc.Sym);
            WriteText("() ");
            CONDWrite(NeedsChain(yyP356), "CHAIN ");
            CONDWrite(IsTopLevel(yyP356->DefFunc.Sym), "TOP ");
            CONDWrite(IsMVFunction(yyP356), "MV ");
            CONDWrite(IsSTVFunction(yyP356), "STV ");
            CONDWrite(UsesFreeVars(yyP356), "UFV ");
            CONDWrite(IsInlined(yyP356), "INLINE ");
            WriteText("\n");
        }
        return yyP356->DefFunc.CGNext;
    }
    if (Tree_IsType(yyP356, kDefProc)) {
        {
            WriteText("PROC ");
            WriteSym(yyP356->DefProc.Sym);
            WriteText("() ");
            CONDWrite(IsAtomicProc(yyP356), "ATOMIC ");
            CONDWrite(NeedsChain(yyP356), "CHAIN ");
            CONDWrite(IsTopLevel(yyP356->DefProc.Sym), "TOP ");
            CONDWrite(UsesFreeVars(yyP356), "UFV ");
            CONDWrite(IsInlined(yyP356), "INLINE ");
            WriteText("\n");
        }
        return yyP356->DefProc.CGNext;
    }
    if (Tree_IsType(yyP356, kDefAFunc)) {
        return yyP356->DefAFunc.CGNext;
    }
    if (Tree_IsType(yyP356, kDefAProc)) {
        return yyP356->DefAProc.CGNext;
    }
    if (yyP356->Kind == kHCode) {
        return yyP356->HCode.CGNext;
    }
    PassFailed("GenCGDebug");
}

bool IsASEntry(tTree yyP357)
{
    if (Tree_IsType(yyP357, kDefProc)) {
        if (yyP357->DefProc.Formals->Kind == kAFormal) {
            if (yyP357->DefProc.Formals->AFormal.Next->Kind == kAFormal) {
                if (Tree_IsType(yyP357->DefProc.Formals->AFormal.Next->AFormal.Next, kNoFormal)) {
                    {
                        if (!(IsASChan(SymbolType(yyP357->DefProc.Formals->AFormal.Sym))))
                            goto try_rule_1;
                        {
                            if (!(IsASChan(SymbolType(
                                    yyP357->DefProc.Formals->AFormal.Next->AFormal.Sym))))
                                goto try_rule_1;
                            {
                                if (!((yyP357->DefProc.Formals->AFormal.U != xxOutput)))
                                    goto try_rule_1;
                                {
                                    if (!((yyP357->DefProc.Formals->AFormal.Next->AFormal.U !=
                                           xxInput)))
                                        goto try_rule_1;
                                }
                            }
                        }
                    }
                    return true;
                try_rule_1:;
                }
            }
        }
    }
    return false;
}

void CodeMainEntryParameters(tTree yyP358)
{
    if (Tree_IsType(yyP358, kDefProc)) {
        if (Tree_IsType(yyP358->DefProc.Formals, kNoFormal)) {
            return;
        }
        if (yyP358->DefProc.Formals->Kind == kAFormal) {
            if (yyP358->DefProc.Formals->AFormal.Next->Kind == kAFormal) {
                if (Tree_IsType(yyP358->DefProc.Formals->AFormal.Next->AFormal.Next, kNoFormal)) {
                    {
                        if (!(IsASChan(SymbolType(yyP358->DefProc.Formals->AFormal.Sym))))
                            goto try_rule_2;
                        {
                            if (!(IsASChan(SymbolType(
                                    yyP358->DefProc.Formals->AFormal.Next->AFormal.Sym))))
                                goto try_rule_2;
                            {
                                if (!((yyP358->DefProc.Formals->AFormal.U != xxOutput)))
                                    goto try_rule_2;
                                {
                                    if (!((yyP358->DefProc.Formals->AFormal.Next->AFormal.U !=
                                           xxInput)))
                                        goto try_rule_2;
                                    {
                                        WriteText("MAINFP->");
                                        WriteSym(yyP358->DefProc.Formals->AFormal.Sym);
                                        WriteText("=&fs;");
                                        NewLine();
                                        WriteText("MAINFP->");
                                        WriteSym(
                                            yyP358->DefProc.Formals->AFormal.Next->AFormal.Sym);
                                        WriteText("=&ts;");
                                        NewLine();
                                    }
                                }
                            }
                        }
                    }
                    return;
                try_rule_2:;

                    {
                        if (!(IsSPChan(SymbolType(yyP358->DefProc.Formals->AFormal.Sym))))
                            goto try_rule_3;
                        {
                            if (!(IsSPChan(SymbolType(
                                    yyP358->DefProc.Formals->AFormal.Next->AFormal.Sym))))
                                goto try_rule_3;
                            {
                                if (!((yyP358->DefProc.Formals->AFormal.U != xxOutput)))
                                    goto try_rule_3;
                                {
                                    if (!((yyP358->DefProc.Formals->AFormal.Next->AFormal.U !=
                                           xxInput)))
                                        goto try_rule_3;
                                    {
                                        WriteText("MAINFP->");
                                        WriteSym(yyP358->DefProc.Formals->AFormal.Sym);
                                        WriteText("=&fs;");
                                        NewLine();
                                        WriteText("MAINFP->");
                                        WriteSym(
                                            yyP358->DefProc.Formals->AFormal.Next->AFormal.Sym);
                                        WriteText("=&ts;");
                                        NewLine();
                                    }
                                }
                            }
                        }
                    }
                    return;
                try_rule_3:;
                }
                if (yyP358->DefProc.Formals->AFormal.Next->AFormal.Next->Kind == kAFormal) {
                    if (Tree_IsType(
                            yyP358->DefProc.Formals->AFormal.Next->AFormal.Next->AFormal.Next,
                            kNoFormal)) {
                        if (Tree_IsType(
                                yyP358->DefProc.Formals->AFormal.Next->AFormal.Next->AFormal.Type,
                                kArray)) {
                            if (yyP358->DefProc.Formals->AFormal.Next->AFormal.Next->AFormal.Type
                                    ->Array.Expr->Kind == kUnBound) {
                                if (Tree_IsType(yyP358->DefProc.Formals->AFormal.Next->AFormal.Next
                                                    ->AFormal.Type->Array.Type,
                                                kInt)) {
                                    {
                                        if (!(IsSPChan(
                                                SymbolType(yyP358->DefProc.Formals->AFormal.Sym))))
                                            goto try_rule_4;
                                        {
                                            if (!(IsSPChan(
                                                    SymbolType(yyP358->DefProc.Formals->AFormal
                                                                   .Next->AFormal.Sym))))
                                                goto try_rule_4;
                                            {
                                                if (!((yyP358->DefProc.Formals->AFormal.U !=
                                                       xxOutput)))
                                                    goto try_rule_4;
                                                {
                                                    if (!((yyP358->DefProc.Formals->AFormal.Next
                                                               ->AFormal.U != xxInput)))
                                                        goto try_rule_4;
                                                    {
                                                        WriteText("MAINFP->");
                                                        WriteSym(
                                                            yyP358->DefProc.Formals->AFormal.Sym);
                                                        WriteText("=&fs;");
                                                        NewLine();
                                                        WriteText("MAINFP->");
                                                        WriteSym(yyP358->DefProc.Formals->AFormal
                                                                     .Next->AFormal.Sym);
                                                        WriteText("=&ts;");
                                                        NewLine();
                                                        WriteText("MAINFP->");
                                                        WriteSym(
                                                            yyP358->DefProc.Formals->AFormal.Next
                                                                ->AFormal.Next->AFormal.Sym);
                                                        WriteText("=mem;");
                                                        NewLine();
                                                        WriteText("MAINFP->");
                                                        WriteSym(
                                                            yyP358->DefProc.Formals->AFormal.Next
                                                                ->AFormal.Next->AFormal.Sym);
                                                        WriteText("_Dim0=mem_size;");
                                                        NewLine();
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    return;
                                try_rule_4:;
                                }
                            }
                        }
                    }
                }
            }
            if (Tree_IsType(yyP358->DefProc.Formals->AFormal.Next, kNoFormal)) {
                if (Tree_IsType(yyP358->DefProc.Formals->AFormal.Type, kArray)) {
                    if (yyP358->DefProc.Formals->AFormal.Type->Array.Expr->Kind == kUnBound) {
                        if (Tree_IsType(yyP358->DefProc.Formals->AFormal.Type->Array.Type, kInt)) {
                            {
                                WriteText("MAINFP->");
                                WriteSym(yyP358->DefProc.Formals->AFormal.Sym);
                                WriteText("=mem;");
                                NewLine();
                                WriteText("MAINFP->");
                                WriteSym(yyP358->DefProc.Formals->AFormal.Sym);
                                WriteText("_Dim0=mem_size;");
                                NewLine();
                            }
                            return;
                        }
                    }
                }
            }
        }
        {
            Message("Main entry point does not have acceptable parameter list", xxError,
                    yyP358->DefProc.Pos);
        }
        return;
    }
    {
        Message("Main Entry Point must be a PROC", xxError, yyP358->Spec.Pos);
    }
    return;

    ;
}

static bool IsSPChan(tTree yyP359)
{
    if (yyP359->Kind == kChan) {
        if (yyP359->Chan.Protocol->Kind == kNamed) {
            {
                if (!((Symbol(yyP359->Chan.Protocol->Named.Sym).Id == MakeIdent("SP", 2))))
                    goto try_rule_1;
            }
            return true;
        try_rule_1:;
        }
    }
    return false;
}

static bool IsASChan(tTree yyP360)
{
    if (yyP360->Kind == kChan) {
        if (yyP360->Chan.Protocol->Kind == kNamed) {
            {
                if (!((Symbol(yyP360->Chan.Protocol->Named.Sym).Id == MakeIdent("AS", 2))))
                    goto try_rule_1;
            }
            return true;
        try_rule_1:;
        }
    }
    return false;
}

void GenStatics(tTree yyP361)
{
    if (yyP361->Kind == kStart) {
        {
            GenStatics(yyP361->Start.Process);
        }
        return;
    }
    if (yyP361->Kind == kNullProcess) {
        {
            GenStatics(yyP361->NullProcess.SpecList);
        }
        return;
    }
    if (yyP361->Kind == kNoSpec) {
        return;
    }
    if (yyP361->Kind == kASpec) {
        {
            GenStatic(yyP361->ASpec.Spec);
            GenStatics(yyP361->ASpec.Next);
        }
        return;
    }
    {
        WriteText("Error in GenStatics - ");
        WriteTreeNode(yyf, yyP361);
    }
    return;

    ;
}

static void GenStatic(tTree yyP362)
{
    if (yyP362->Kind == kVal) {
        {
            if (!((IsPrimType(ExprType(yyP362->Val.Expr)))))
                goto try_rule_1;
        }
        return;
    try_rule_1:;

        {
            if (!((IsZeroSizeType(ExprType(yyP362->Val.Expr)))))
                goto try_rule_2;
            {
                WriteText("static ");
                CCodeType(ExprType(yyP362->Val.Expr));
                WriteText(" *");
                WriteStaticSym(yyP362->Val.Sym);
                WriteText(" = NULL;");
                NewLine();
            }
        }
        return;
    try_rule_2:;

        if (Tree_IsType(yyP362->Val.Expr, kStringElement)) {
            {
                WriteText("static BYTE ");
                WriteStaticSym(yyP362->Val.Sym);
                WriteText("[] = ");
                CodeConstArray(ExprType(yyP362->Val.Expr), yyP362->Val.Expr->StringElement.CA);
                WriteText(";");
                NewLine();
            }
            return;
        }
        if (yyP362->Val.Expr->Kind == kElementalExpr) {
            {
                WriteText("static ");
                CCodeType(ExprType(yyP362->Val.Expr));
                WriteText(" ");
                WriteStaticSym(yyP362->Val.Sym);
                CCodeTypeId(ExprType(yyP362->Val.Expr));
                WriteText(" = ");
                CodeConstArray(ExprType(yyP362->Val.Expr->ElementalExpr.Elemental),
                               yyP362->Val.Expr->ElementalExpr.Elemental->Elemental.CA);
                WriteText(";");
                NewLine();
            }
            return;
        }
    }
    if (Tree_IsType(yyP362, kValRetypes)) {
        {
            if (!((IsPrimType(yyP362->ValRetypes.Type))))
                goto try_rule_5;
        }
        return;
    try_rule_5:;

        {
            if (!((IsZeroSizeType(ExprType(yyP362->ValRetypes.Expr)))))
                goto try_rule_6;
            {
                WriteText("static ");
                CCodeType(yyP362->ValRetypes.Type);
                WriteText(" *");
                WriteStaticSym(yyP362->ValRetypes.Sym);
                WriteText(" = NULL;");
                NewLine();
            }
        }
        return;
    try_rule_6:;

        if (Tree_IsType(yyP362->ValRetypes.Expr, kStringElement)) {
            {
                WriteText("static ");
                CCodeType(yyP362->ValRetypes.Type);
                WriteText(" ");
                WriteStaticSym(yyP362->ValRetypes.Sym);
                CCodeTypeId(yyP362->ValRetypes.Type);
                WriteText(" = ");
                CodeConstArray(yyP362->ValRetypes.Type, yyP362->ValRetypes.Expr->StringElement.CA);
                WriteText(";");
                NewLine();
            }
            return;
        }
        if (yyP362->ValRetypes.Expr->Kind == kElementalExpr) {
            {
                WriteText("static ");
                CCodeType(yyP362->ValRetypes.Type);
                WriteText(" ");
                WriteStaticSym(yyP362->ValRetypes.Sym);
                CCodeTypeId(yyP362->ValRetypes.Type);
                WriteText(" = ");
                CodeConstArray(yyP362->ValRetypes.Type,
                               yyP362->ValRetypes.Expr->ElementalExpr.Elemental->Elemental.CA);
                WriteText(";");
                NewLine();
            }
            return;
        }
        {
            if (!(IsPrimType(ExprType(yyP362->ValRetypes.Expr))))
                goto try_rule_9;
            {
                WriteText("static ");
                CCodeType(yyP362->ValRetypes.Type);
                WriteText(" ");
                WriteStaticSym(yyP362->ValRetypes.Sym);
                CCodeTypeId(yyP362->ValRetypes.Type);
                WriteText(" = ");
                {
                    unsigned char tmp[8];
                    tConstArray CA = (tConstArray)tmp;

                    WriteConstArray(ExprType(yyP362->ValRetypes.Expr),
                                    ValConstExpr(yyP362->ValRetypes.Expr), CA);
                    RetypeConst(PrimTypeSize(ExprType(yyP362->ValRetypes.Expr)), CA,
                                PrimTypeSize(ArrayPrimType(yyP362->ValRetypes.Type)), CA);
                    CodeConstArray(yyP362->ValRetypes.Type, CA);
                }
                WriteText(";");
                NewLine();
            }
        }
        return;
    try_rule_9:;
    }

    switch (yyP362->Kind) {
    case kAVal:
    case kVal:
    case kValRetypes:
    case kValReshapes: {
        Message("VAL constant cannot be calculated at compile time", xxError, yyP362->AVal.Pos);
    }
        return;

    case kDefAProc:
    case kDefProc:
    case kInlineDefProc:
    case kPrototypeProc:
        return;

    case kDefAFunc:
    case kDefFunc:
    case kInlineDefFunc:
    case kDefIsFunc:
    case kInlineDefIsFunc:
    case kPrototypeFunc:
        return;

    case kHCode:
        return;

    case kNullSpec:
        return;

    case kDefAPro:
    case kDefSeqPro:
    case kDefTagPro:
        return;

    case kDeclType:
        return;
    }

    {
        WriteText("Error in GenStatic - ");
        WriteTreeNode(yyf, yyP362);
    }
    return;

    ;
}

static void CodeConstArray(tTree yyP364, tConstArray yyP363)
{
    static bool dowarn = true;
    if (Tree_IsType(yyP364, kUserStructTypes)) {
        {
            if (!((dowarn)))
                goto try_rule_1;
            {
                Message("Code generator has assumed target endianness is compiler endianness",
                        xxWarning, yyP364->UserStructTypes.Pos);
                dowarn = false;
                if (!((false)))
                    goto try_rule_1;
            }
        }
        return;
    try_rule_1:;

        {
            WriteText("{");

            {
                int i;
                int sz = CalcTypeSize(yyP364);
                line_count = 0;

                for (i = 0; i < sz; i += USER_ALIGNMENT) {
                    if (i)
                        WriteChar(',');

                    WritetInt(*((tInt *)(yyP363 + i)), true);
                    line_count++;
                }
            }

            WriteText("}");
        }
        return;
    }
    if (Tree_IsType(yyP364, kArray)) {
        if (Tree_IsType(yyP364->Array.Type, kPrimitive)) {
            {
                WriteText("{");
                {
                    int i;
                    int sz = PrimTypeSize(yyP364->Array.Type);
                    for (i = 0; i < ValConstInt(yyP364->Array.Expr); ++i) {
                        if (i)
                            WriteChar(',');
                        if (line_count == MAX_CONSTS_LINE) {
                            line_count = 0;
                            NewLine();
                            WriteStr("   ");
                        }
                        CodeConstExpr(yyP364->Array.Type,
                                      ReadConstArray(yyP364->Array.Type, yyP363 + (sz * i)));
                        line_count++;
                    }
                }
                WriteText("}");
            }
            return;
        }
        {
            WriteText("{");
            {
                int i, sz;
                sz = CalcTypeSize(yyP364->Array.Type);
                for (i = 0; i < ValConstInt(yyP364->Array.Expr); ++i) {
                    if (i)
                        WriteChar(',');
                    CodeConstArray(yyP364->Array.Type, yyP363 + i * sz);
                    line_count++;
                }
            }
            WriteText("}");
        }
        return;
    }
    PassFailed("CodeConstArray");
    ;
}

static void GenStaticExpr(tTree yyP365)
{
    if (yyP365->Kind == kElementalExpr) {
        if (Tree_IsType(yyP365->ElementalExpr.Elemental, kTable)) {
            {
                WriteText("{ ");
                GenStaticExprList(yyP365->ElementalExpr.Elemental->Table.ExprList);
                WriteText(" }");
            }
            return;
        }
    }
    if (yyP365->Kind == kString) {
        {
            WriteText("\"");
            WriteStrRef(yyP365->String.Value);
            WriteText("\"");
        }
        return;
    }
    {
        if (!((IsConstExpr(yyP365))))
            goto try_rule_3;
        {
            CodeExpr(yyP365);
        }
    }
    return;
try_rule_3:;

    {
        Message("VAL constant cannot be calculated at compile time", xxError, yyP365->Expr.Pos);
    }
    return;

    ;
}

static void GenStaticElement(tTree yyP367, int yyP366)
{
    if (Tree_IsType(yyP367, kIdentifier)) {
        {
            WriteText("&");
            WriteStaticSym(yyP367->Identifier.Sym);
            WriteText("[");
            WriteInt(yyP366);
            WriteText("]");
        }
        return;
    }
    if (yyP367->Kind == kSubscript) {
        {
            GenStaticElement(yyP367->Subscript.Next, ValConstInt(yyP367->Subscript.Expr));
            WriteText("[");
            WriteInt(yyP366);
            WriteText("]");
        }
        return;
    }
    if (yyP367->Kind == kRange) {
        {
            GenStaticElement(yyP367->Range.Next, ValConstInt(yyP367->Range.From) + yyP366);
        }
        return;
    }
    PassFailed("GenStaticElement");
    ;
}

static void GenStaticExprList(tTree yyP368)
{
    if (yyP368->Kind == kAnExpr) {
        if (yyP368->AnExpr.Next->Kind == kNoExpr) {
            {
                GenStaticExpr(yyP368->AnExpr.Expr);
            }
            return;
        }
        {
            GenStaticExpr(yyP368->AnExpr.Expr);
            WriteText(", ");
            GenStaticExprList(yyP368->AnExpr.Next);
        }
        return;
    }
    PassFailed("GenStaticExprList");
    ;
}

void GenShowValue(tTree yyP371, tTree yyP370, tSymbol yyP369)
{
    if (yyP371->Kind == kATagPro) {
        return;
    }
    if (yyP371->Kind == kDefTagPro) {
        return;
    }
    {
        if (!((Tree_IsType(yyP371, kAFormal) &&
               (Tree_IsType(SymbolKind(CalcParent(SymbolKind(yyP369))), kPrototypeProc) ||
                Tree_IsType(SymbolKind(CalcParent(SymbolKind(yyP369))), kPrototypeFunc)))))
            goto try_rule_3;
    }
    return;
try_rule_3:;

    if (Tree_IsType(yyP371, kDefAProc)) {
        {
            WriteText("printf(\"");
            WriteSym(yyP369);
            WriteText("\");");
        }
        return;
    }
    if (Tree_IsType(yyP371, kDefAFunc)) {
        {
            WriteText("printf(\"");
            WriteSym(yyP369);
            WriteText("\");");
        }
        return;
    }
    if (yyP370 == NULL) {
        return;
    }
    if (Tree_IsType(yyP370, kArray)) {
        if (Tree_IsType(yyP370->Array.Type, kArray)) {
            {
                NewLine();
                WriteText("{ int i;");
                Indent();
                GenShowSizes(yyP370, yyP369, 0);
                WriteText("for(i=0;i<s0;i++)");
                NewLine();
                WriteText("{");
                Indent();
                GenShowTests(yyP370, yyP369, 0);
                WriteText("else putchar(',');");
                Outdent();
                WriteText("}");
                Outdent();
                WriteText("}");
            }
            return;
        }
        if (yyP370->Array.Expr->Kind == kUnBound) {
            {
                WriteText("ShowArray");
                CCodeType(yyP370->Array.Type);
                WriteText("((");
                CCodeTypeName(yyP370->Array.Type, true);
                GenShowSym(Symbol(yyP369).Kind, yyP369);
                WriteText("),");
                GenShowSym(Symbol(yyP369).Kind, yyP369);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP370));
                WriteText(");");
            }
            return;
        }
        {
            if (!((IsConstExpr(yyP370->Array.Expr))))
                goto try_rule_9;
            {
                WriteText("ShowArray");
                CCodeType(yyP370->Array.Type);
                WriteText("(");
                GenShowSym(Symbol(yyP369).Kind, yyP369);
                WriteText(",");
                CodeExpr(yyP370->Array.Expr);
                WriteText(");");
            }
        }
        return;
    try_rule_9:;

        return;
    }
    if (yyP370->Kind == kTimer) {
        return;
    }
    {
        WriteText("Show");
        CCodeType(yyP370);
        WriteText("(");
        GenShowSym(Symbol(yyP369).Kind, yyP369);
        WriteText(");");
    }
    return;

    ;
}

static void GenShowSizes(tTree yyP374, tSymbol yyP373, int yyP372)
{
    if (Tree_IsType(yyP374, kArray)) {
        if (yyP374->Array.Expr->Kind == kUnBound) {
            if (Tree_IsType(yyP374->Array.Type, kArray)) {
                if (Tree_IsType(yyP374->Array.Type->Array.Type, kArray)) {
                    {
                        GenShowSizes(yyP374->Array.Type, yyP373, yyP372 + 1);
                        WriteText("int s");
                        WriteInt(yyP372);
                        WriteText("= s");
                        WriteInt(yyP372 + 1);
                        WriteText("*");
                        GenShowSym(Symbol(yyP373).Kind, yyP373);
                        WriteStr(DIM);
                        WriteInt(TypeDepth(yyP374));
                        WriteText(";");
                        NewLine();
                    }
                    return;
                }
            }
            {
                GenShowSizes(yyP374->Array.Type, yyP373, yyP372 + 1);
                WriteText("int s");
                WriteInt(yyP372);
                WriteText("=");
                GenShowSym(Symbol(yyP373).Kind, yyP373);
                WriteStr(DIM);
                WriteInt(TypeDepth(yyP374));
                WriteText(";");
                NewLine();
            }
            return;
        }
        if (Tree_IsType(yyP374->Array.Type, kArray)) {
            if (Tree_IsType(yyP374->Array.Type->Array.Type, kArray)) {
                {
                    GenShowSizes(yyP374->Array.Type, yyP373, yyP372 + 1);
                    WriteText("int s");
                    WriteInt(yyP372);
                    WriteText("= s");
                    WriteInt(yyP372 + 1);
                    WriteText("*");
                    CodeExpr(yyP374->Array.Expr);
                    WriteText(";");
                    NewLine();
                }
                return;
            }
        }
        {
            GenShowSizes(yyP374->Array.Type, yyP373, yyP372 + 1);
            WriteText("int s");
            WriteInt(yyP372);
            WriteText("=");
            CodeExpr(yyP374->Array.Expr);
            WriteText(";");
            NewLine();
        }
        return;
    }
    PassFailed("GenShowSizes");
    ;
}

static void GenShowTests(tTree yyP377, tSymbol yyP376, int yyP375)
{
    if (Tree_IsType(yyP377, kArray)) {
        if (Tree_IsType(yyP377->Array.Type, kArray)) {
            {
                WriteText("if ((i%s");
                WriteInt(yyP375);
                WriteText(")==0) LP; ");
                GenShowTests(yyP377->Array.Type, yyP376, yyP375 + 1);
                WriteText("if (((i+1)%s");
                WriteInt(yyP375);
                WriteText(")==0) RP; ");
            }
            return;
        }
        if (yyP377->Array.Type->Kind == kChan) {
            {
                NewLine();
                WriteText("ShowArray");
                CCodeType(yyP377->Array.Type);
                WriteText("(((");
                CCodeType(yyP377->Array.Type);
                WriteText("**)");
                GenShowSym(Symbol(yyP376).Kind, yyP376);
                WriteText(")+(i*s");
                WriteInt(yyP375);
                WriteText("), s");
                WriteInt(yyP375);
                WriteText(");");
                NewLine();
            }
            return;
        }
        {
            NewLine();
            WriteText("ShowArray");
            CCodeType(yyP377->Array.Type);
            WriteText("(((");
            CCodeType(yyP377->Array.Type);
            WriteText("*)");
            GenShowSym(Symbol(yyP376).Kind, yyP376);
            WriteText(")+(i*s");
            WriteInt(yyP375);
            WriteText("), s");
            WriteInt(yyP375);
            WriteText(");");
            NewLine();
        }
        return;
    }
    PassFailed("GenShowTests");
    ;
}

static void GenShowSymRef(tTree yyP379, tSymbol yyP378)
{
    {
        if (!((!IsScalarType(SymbolType(yyP378)))))
            goto try_rule_1;
    }
    return;
try_rule_1:;

    {
        if (!((IsChanType(SymbolType(yyP378)))))
            goto try_rule_2;
    }
    return;
try_rule_2:;

    switch (yyP379->Kind) {
    case kAFormal:
        if (yyP379->AFormal.By->Kind == kByRef) {
            {
                WriteText("*");
            }
            return;
        }
        if (yyP379->AFormal.By->Kind == kByVal) {
            return;
        }
        break;
    case kAnId:
        return;

    case kReplicator:
        return;

    case kIs:
        return;

    case kRetypes:
    case kReshapes:
        return;

    case kVal:
        return;

    case kValRetypes:
    case kValReshapes:
        return;
    }

    {
        WriteText("** Error in GenShowSymRef -");
        WriteTreeNode(yyf, yyP379);
        WriteText(" **");
        NewLine();
    }
    return;

    ;
}

static void GenShowSym(tTree yyP381, tSymbol yyP380)
{
    if (yyP381->Kind == kVal) {
        {
            if (!((IsPrimType(ExprType(yyP381->Val.Expr)) && IsConstExpr(yyP381->Val.Expr))))
                goto try_rule_1;
            {
                CodeConstExpr(ExprType(yyP381->Val.Expr), ValConstExpr(yyP381->Val.Expr));
            }
        }
        return;
    try_rule_1:;
    }
    if (Tree_IsType(yyP381, kValRetypes)) {
        {
            if (!((IsPrimType(yyP381->ValRetypes.Type) && IsConstExpr(yyP381->ValRetypes.Expr))))
                goto try_rule_2;
            {
                CodeConstExpr(yyP381->ValRetypes.Type, EvalConstId(yyP381));
            }
        }
        return;
    try_rule_2:;
    }
    {
        if (!((Symbol(yyP380).Depth == 0)))
            goto try_rule_3;
        {
            WriteSym(yyP380);
        }
    }
    return;
try_rule_3:;

    {
        if (!((IsLocal(yyP380))))
            goto try_rule_4;
    }
    return;
try_rule_4:;

    {
        GenShowSymRef(yyP381, yyP380);
        WriteText("((tSF_");
        WriteSym(CalcParent(SymbolKind(yyP380)));
        WriteText(" *)FP)->");
        WriteSym(yyP380);
    }
    return;

    ;
}

void CShowSym(tTree yyP383, tSymbol yyP382)
{
    if (yyP383->Kind == kVal) {
        {
            if (!((IsPrimType(ExprType(yyP383->Val.Expr)) && IsConstExpr(yyP383->Val.Expr))))
                goto try_rule_1;
            {
                CodeConstExpr(ExprType(yyP383->Val.Expr), ValConstExpr(yyP383->Val.Expr));
            }
        }
        return;
    try_rule_1:;
    }
    if (Tree_IsType(yyP383, kValRetypes)) {
        {
            if (!((IsPrimType(yyP383->ValRetypes.Type) && IsConstExpr(yyP383->ValRetypes.Expr))))
                goto try_rule_2;
            {
                CodeConstExpr(yyP383->ValRetypes.Type, EvalConstId(yyP383));
            }
        }
        return;
    try_rule_2:;
    }
    {
        CodeSymRef(yyP383, yyP382, false);
    }
    return;

    ;
}

int MapKinds(tTree yyP386, tTree yyP385, tSymbol yyP384)
{
    if (yyP386 == NULL) {
        return 0;
    }
    if (Tree_IsType(yyP386, kDefProc)) {
        return 3;
    }
    if (yyP386->Kind == kPrototypeProc) {
        {
            if (!((yyP386->DefAProc.U == xxUsed)))
                goto try_rule_3;
        }
        return 10;
    try_rule_3:;

        return 0;
    }
    if (yyP385 == NULL) {
        return 0;
    }

    switch (yyP386->Kind) {
    case kDefFunc:
    case kInlineDefFunc:
        return 2;

    case kPrototypeFunc: {
        if (!((yyP386->DefAFunc.U == xxUsed)))
            goto try_rule_7;
    }
        return 10;
    try_rule_7:;

        return 0;

    case kAFormal: {
        if (!((IsNonLocal(yyP384))))
            goto try_rule_9;
    }
        return 1;
    try_rule_9:;

        break;
    case kAnId: {
        if (!((IsNonLocal(yyP384))))
            goto try_rule_10;
    }
        return 4;
    try_rule_10:;

        break;
    case kVal: {
        if (!((IsNonLocal(yyP384))))
            goto try_rule_11;
    }
        return 5;
    try_rule_11:;

        break;
    case kValRetypes:
    case kValReshapes: {
        if (!((IsNonLocal(yyP384))))
            goto try_rule_12;
    }
        return 6;
    try_rule_12:;

        break;
    case kIs: {
        if (!((IsNonLocal(yyP384))))
            goto try_rule_13;
    }
        return 7;
    try_rule_13:;

        break;
    case kRetypes:
    case kReshapes: {
        if (!((IsNonLocal(yyP384))))
            goto try_rule_14;
    }
        return 8;
    try_rule_14:;

        break;
    case kReplicator: {
        if (!((IsNonLocal(yyP384))))
            goto try_rule_15;
    }
        return 9;
    try_rule_15:;

        break;
    }

    return 0;
}

tSymbol CalcParent(tTree T)
{
    if (T == NULL) {
        return NoSymbol;
    }

    switch (T->Kind) {
    case kATagPro:
        return NoSymbol;

    case kDefTagPro:
        return NoSymbol;

    case kDefSeqPro:
        return NoSymbol;

    case kTableElement:
    case kTable:
    case kUserLiteral:
    case kTableExpr:
    case kTableSubscript:
    case kTableRange:
        return NoSymbol;

    case kAnId:
        return T->AnId.Parent;

    case kAVal:
    case kVal:
    case kValRetypes:
    case kValReshapes:
        return T->AVal.Parent;

    case kIs:
        return T->Is.Parent;

    case kReplicator:
        return T->Replicator.Parent;

    case kRetypes:
    case kReshapes:
        return T->Retypes.Parent;

    case kAFormal:
        return T->AFormal.Parent;

    case kValof:
        return T->Valof.Parent;

    case kDefProc:
    case kInlineDefProc:
        return T->DefProc.Parent;

    case kDefFunc:
    case kInlineDefFunc:
        return T->DefFunc.Parent;

    case kPrototypeProc:
        return T->PrototypeProc.Parent;

    case kPrototypeFunc:
        return T->PrototypeFunc.Parent;
    }

    {
        fprintf(stderr, "Fell through CalcParent with\n");
        WriteTreeNode(stderr, T);
    }
    return 0;
}

tIdent CalcModule(tTree yyP387)
{
    if (yyP387->Kind == kPrototypeFunc) {
        return yyP387->PrototypeFunc.Module;
    }
    if (yyP387->Kind == kPrototypeProc) {
        return yyP387->PrototypeProc.Module;
    }
    return NoIdent;
}

tStringRef CalcHeader(tTree yyP388)
{
    if (yyP388->Kind == kPrototypeFunc) {
        return yyP388->PrototypeFunc.Pos.File;
    }
    if (yyP388->Kind == kPrototypeProc) {
        return yyP388->PrototypeProc.Pos.File;
    }
    return NULL;
}

tUsage CalcUsage(tTree yyP389)
{
    if (yyP389->Kind == kPrototypeFunc) {
        return yyP389->PrototypeFunc.U;
    }
    if (yyP389->Kind == kPrototypeProc) {
        return yyP389->PrototypeProc.U;
    }
    PassFailed("CalcUsage");
}

static bool IsInlined(tTree yyP390)
{
    if (yyP390->Kind == kInlineDefProc) {
        return true;
    }
    if (yyP390->Kind == kInlineDefFunc) {
        return true;
    }
    if (yyP390->Kind == kInlineDefIsFunc) {
        return true;
    }
    return false;
}

static bool IsFieldExpr(tTree yyP391)
{
    if (yyP391->Kind == kElementalExpr) {
        if (Tree_IsType(yyP391->ElementalExpr.Elemental, kIdentifier)) {
            {
                if (!((Tree_IsType(SymbolKind(yyP391->ElementalExpr.Elemental->Identifier.Sym),
                                   kAField))))
                    goto try_rule_1;
            }
            return true;
        try_rule_1:;
        }
    }
    return false;
}

static int GetFieldOffset(tTree yyP393, tTree yyP392)
{
    if (yyP392->Kind == kElementalExpr) {
        if (Tree_IsType(yyP392->ElementalExpr.Elemental, kIdentifier)) {
            {
                if (!((Tree_IsType(SymbolKind(yyP392->ElementalExpr.Elemental->Identifier.Sym),
                                   kAField))))
                    goto try_rule_1;
            }
            return CalcOffset(yyP393, SymbolKind(yyP392->ElementalExpr.Elemental->Identifier.Sym));
        try_rule_1:;
        }
    }
    PassFailed("GetFieldOffset");
}

bool IsLocal(tSymbol yyP394)
{
    {
        if (!((!IsNonLocal(yyP394))))
            goto try_rule_1;
    }
    return true;
try_rule_1:;

    return false;
}

bool IsNonLocal(tSymbol yyP395)
{
    {
        if (!((SymbolUsage(yyP395) & (xxNLRead | xxNLWrite))))
            goto try_rule_1;
    }
    return true;
try_rule_1:;

    {
        if (!((!(SymbolUsage(yyP395) & xxAtomic))))
            goto try_rule_2;
    }
    return true;
try_rule_2:;

    return false;
}

bool IsAtomic(tTree yyP396)
{
    {
        if (!((IS_Mode(xxPrettyC))))
            goto try_rule_1;
    }
    return true;
try_rule_1:;

    if (Tree_IsType(yyP396, kProcess)) {
        {
            if (!((yyP396->Process.ATOMIC)))
                goto try_rule_2;
        }
        return true;
    try_rule_2:;
    }
    if (Tree_IsType(yyP396, kAChoices)) {
        {
            if (!((yyP396->AChoices.ATOMIC)))
                goto try_rule_3;
        }
        return true;
    try_rule_3:;
    }
    if (yyP396->Kind == kReplicator) {
        {
            if (!((yyP396->Replicator.AtomicSpec)))
                goto try_rule_4;
        }
        return true;
    try_rule_4:;
    }
    return false;
}

static bool IsMVFunction(tTree yyP397)
{
    if (yyP397->DefFunc.TypeList->Kind == kAType) {
        if (yyP397->DefFunc.TypeList->AType.Next->Kind == kAType) {
            return true;
        }
    }
    return false;
}

bool IsSTVFunction(tTree yyP398)
{
    if (yyP398 == NULL) {
        {
            if (!((1)))
                goto try_rule_1;
        }
        return true;
    try_rule_1:;
    }
    if (yyP398->DefFunc.TypeList->Kind == kAType) {
        if (yyP398->DefFunc.TypeList->AType.Next->Kind == kNoType) {
            {
                if (!((!IsScalarType(yyP398->DefFunc.TypeList->AType.Type))))
                    goto try_rule_2;
            }
            return true;
        try_rule_2:;
        }
    }
    return false;
}

static bool IsNewSymbol(tSymbol yyP399)
{
    {
        if (!((SymTable[yyP399].Id == NoIdent)))
            goto try_rule_1;
    }
    return true;
try_rule_1:;

    return false;
}

static void BeginBlock(tTree yyP400)
{
    {
        GenLocalInits(yyP400);
    }
    return;

    ;
}

static void EndBlock(tTree yyP401)
{
    {
        GenResults(yyP401);
    }
    return;

    ;
}

static void BeginAtomicBlock(tTree yyP404, tTree yyP403, bool yyP402)
{
    {
        OpenBlock(yyP402);
        GenLocalSpecs(yyP404);
        if (!((false)))
            goto try_rule_1;
    }
    return;
try_rule_1:;

    {
        if (!((yyP403 != NoTree)))
            goto try_rule_2;
        {
            GenLocalRep(yyP403);
            if (!((false)))
                goto try_rule_2;
        }
    }
    return;
try_rule_2:;

    {
        GenLocalInits(yyP404);
    }
    return;

    ;
}

static void EndAtomicBlock(tTree yyP405)
{
    {
        GenResults(yyP405);
        CloseBlock();
    }
    return;

    ;
}

void MarkRefParent(tSymbol yyP408, tTree yyP407, tVUsage yyP406)
{
    {
        if (!((IsTopLevel(yyP408))))
            goto try_rule_1;
    }
    return;
try_rule_1:;

    if (Tree_IsType(yyP407, kDefAProc)) {
        {
            if (!((SymbolDepth(yyP408) <= SymbolDepth(yyP407->DefAProc.Sym))))
                goto try_rule_2;
            {
                AddVUsage(yyP407->DefAProc.Sym, yyP406);
                MarkRefParent(yyP408, SymbolKind(yyP407->DefAProc.Parent), yyP406);
            }
        }
        return;
    try_rule_2:;
    }
    if (Tree_IsType(yyP407, kDefAFunc)) {
        {
            if (!((SymbolDepth(yyP408) <= SymbolDepth(yyP407->DefAFunc.Sym))))
                goto try_rule_3;
            {
                AddVUsage(yyP407->DefAFunc.Sym, yyP406);
                MarkRefParent(yyP408, SymbolKind(yyP407->DefAFunc.Parent), yyP406);
            }
        }
        return;
    try_rule_3:;
    }
    return;

    ;
}
