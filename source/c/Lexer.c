/*{{{  file banner*/
/*@(#)=====================================================*\
||@(#)  Project : GPMIMD ESPRIT P5404
||@(#)  Authors : Mark Debbage, Mark Hill, Denis Nicole and Sean Wykes
||@(#)            University of Southampton
||  
||@(#)    Title :  Lexical Analyser
||@(#)   System : Occam 2 C
||@(#) Filename : Lexer.c
||@(#)  Version : 1.3
||@(#)     Date : 3/4/97
\*@(#)====================================================*/
/*}}}*/

/*{{{  ORIGINAL HEADER */
/*
 * OCCAM2 lexical analysis routine
 * 
 * pjmp  HRC  9/3/89 mbh     uk.ac.soton.ecs  4/12/92 modified for GMD tools
 * 
 */

/*
 * This work is in the public domain. It was written by Peter Polkinghorne in
 * 1986 & 1989 at GEC Hirst Research Centre, Wembley, England. No liability
 * is accepted or warranty given by the Author, still less my employers.
 */
/*}}}*/
/*{{{  includes*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

#include "Scanner.h"
#include "Errors.h"
#include "CompilerMemory.h"
#include "Tree.h"
#include "Fopenenv.h"
#include "Symbol.h"
#include "OccamParser.h"
#include "TokenMatcher.h"

extern bool showinfo;
/*}}}*/
/*{{{  defines*/
#define  Error(s) { fprintf(stderr,"Fatal Error - %s\n",s); exit(-1); }

#define  STARTBUF  1024

/*}}}*/

/*{{{  global variables*/
static uint32_t lineExtent = STARTBUF;
static char *line = NULL;

static char *yytext;
static uint32_t textExtent = STARTBUF;
static int yylen;

static int llen;          /* how much in line */
static int nolines = 0;   /* no of lines */
static int curind;     /* current indentation */
static int indent = 0; /* this lines indent */

static int idx = 0;  /* token idx */
static int sind = 0;   /* start of current token */

int yylineno = 1;
bool firsttok=true;
bool colon_ended = false;
int tab_size = 8;
bool no_tabs = false;
static bool tab_error = false;
static bool between_brackets = false;

static FILE *infile=NULL;

static enum lexstate
{
  Start, Rest, Eof, DoEol, DoCStr, IgnoreIndentedText, IgnoreIndentedTextEol
} state = Start;

/*}}}*/
/*{{{  Tokens */
struct KeyList
{
  char *Name;
  int Val;
};

#define KEYWORD(token) SPOC_TOK_##token
#include "KeyTable.h"
#define IsUdtToken(t) ((t>(NoTokens+NoKeywords))&&(t<=(NoTokens+NoKeywords+NoKeywords_udt)))
#define IsImsToken(t) ((t>(NoTokens+NoKeywords+NoKeywords_udt))&&(t<=(NoTokens+NoKeywords+NoKeywords_udt+NoKeywords_ims)))
struct KeyList *KeyStart[26], *KeyEnd[26];

/*}}}*/
/*{{{  ScanAttribute declaration*/
tScanAttribute Attribute;

/*}}}*/

/*{{{  coping with include files */
#define  MAXINCS  10

static struct
{
  tStringRef name;
  int line;
  int indent;
  FILE *ptr;
  int mode;
} file[MAXINCS];

static int inclevel = 0;

/*{{{  int LUIncludeLevel(f) */
int LUIncludeLevel(f)
tStringRef f;
{
  int i;

  for (i = 0; i < MAXINCS; i++)
    if (file[i].name == f)
      return (i);
  return (-1);
}

/*}}}*/

static char here[] = "./" ;

/*{{{  FILE *OpenInclude(inc)*/
FILE *OpenInclude(inc)
char *inc;
{
  FILE *fi;
  char *path;
  
  fi = fopenenv(inc,"r",OSEARCH,ODEFAULT_LIB,&path);
  if (showinfo && fi!=NULL)
  {
    fprintf(stderr,"Information - Reading file %s\n",path);
  }
  return fi;
}
/*}}}*/

/*{{{  void CloseInclude(fptr)*/
void CloseInclude(fptr)
FILE *fptr;
{
  if (ferror(fptr)|| fclose(fptr))
    Message("Error reading #INCLUDE file ", xxFatal, Attribute.Position);
}
/*}}}*/

/*{{{  bool EnterInclude(tStringRef incf,int NewMode)*/
bool EnterInclude(tStringRef incf,int NewMode)
{ 
  yylineno += nolines; nolines = 0;
  file[inclevel].line = yylineno;
  file[inclevel].indent = indent;
  file[inclevel].mode = ExtnModes;
  inclevel++;
  file[inclevel].name = incf;

  {  
    char f[256];
    
    StGetString(file[inclevel].name, f);

    if ((file[inclevel].ptr = OpenInclude(f)) == NULL)
    {
      inclevel--;
      return false;
    }
    else
    {
      ExtnModes=NewMode;
      yylineno = 1;
      indent = 0;
      curind = 0;  
      infile = file[inclevel].ptr;
      return true;
    }
  }  
}
/*}}}*/
/*}}}*/
/*{{{  static void UpdatePosition()*/
static void UpdatePosition()
{
  static int old_cntlen = 0;
  static int old_yylineno = 0;
  static int old_col = 0;
  int i = 0;
  int col=0;
  int cntlen= (sind<(llen-1)) ? sind : (llen-1);

  if (0 == llen) cntlen = 0;
  
  if (yylineno==old_yylineno && Attribute.Position.File==file[inclevel].name)
  {    
    i = old_cntlen;
    col = old_col;
    
  }
  else 
    Attribute.Position.Line = yylineno;
  
  for (;i<cntlen;i++)
  {
    if (line[i]=='\n')
    {
      Attribute.Position.Line++;
      col=0;
    }
    else
      col++;
  }
  Attribute.Position.Column = col;
  Attribute.Position.File = file[inclevel].name;
  old_cntlen = cntlen;
  old_col = col;
  old_yylineno = yylineno;
}
/*}}}*/

/*{{{  coping with VAL of indentation */
#define MAXVALOF 100
static int valofi = 0;
static int valofs[MAXVALOF] = {0};  
static int lasttok = -1;

/*{{{  void PushTokenColumn()*/
void PushTokenColumn()
{
  if (++valofi==MAXVALOF)
  {
    Message("Exceeded limits of expression indentation stack",xxFatal,Attribute.Position);
    valofi--;
  }
  if (Attribute.Position.Column<(2*curind))
  {
    Message("Insufficient indentation",xxError,Attribute.Position);
    valofs[valofi]=0;
  }
  else
    valofs[valofi]=Attribute.Position.Column-2*curind;
}
/*}}}*/
/*{{{  void PushColumn(int l)*/
void PushColumn(int l)
{
  if (++valofi==MAXVALOF)
  {
    Message("Exceeded limits of expression indentation buffer",xxFatal,Attribute.Position);
    valofi--;
  }
  if (l<(2*curind))
  {
    Message("Insufficient indentation",xxError,Attribute.Position);
    valofs[valofi]=0;
  }
  else
    valofs[valofi]=l-2*curind;
}
/*}}}*/
/*{{{  void PopColumn()*/
void PopColumn()
{
  if (--valofi<0)
  {
    Message("Attempted pop from empty expression indentation stack",xxFatal,Attribute.Position);
    valofi = 0;
  }
}
/*}}}*/
/*}}}*/
/*{{{  void InitScanner(name,fptr) */
void InitScanner(name, fptr)
char *name;
FILE *fptr;
{
  struct KeyList *p;
  int i, j;

  for (i = 0; i < 26; ++i)
    KeyStart[i] = (struct KeyList *) NULL;

  for (p = &KeyTable[0]; p->Name; ++p)
  {
    j = tolower(p->Name[0]) - 'a';
    if (KeyStart[j] == (struct KeyList *) NULL)
      KeyStart[j] = p;
    KeyEnd[j] = p;
  }

  for (i = 0; i < MAXINCS; i++)
    file[0].name = NULL;

  file[0].name = PutString(name, strlen(name));
  file[0].ptr = fptr;

  infile = fptr;

  Attribute.Position = NoPosition;
  Attribute.Position.File = file[0].name;

  tab_error = false;
  line = CompilerArray(lineExtent, sizeof(*line));
  yytext = CompilerArray(textExtent, sizeof(*yytext));
}

/*}}}*/
/*{{{  static int LUKeyword(char *s, int n)*/
static int LUKeyword(char *s, int n)
{
  register struct KeyList *pk;
  int k;

  if (!isalpha(*s) || !isupper(*s))
    return (-1);

  k = *s - 'A';

  for (pk = KeyStart[k]; pk && pk <= KeyEnd[k]; ++pk)
  {
    register char *key, *text;
    register int count = 0;

    key = pk->Name;
    text = s;

    while (*key && *key == *text++)
    {
      key++;
      count++;
    }

    if (*key == 0 && count == n)/* Matches table entry */
    {
      if (IsImsToken(pk->Val)&&(!IS_Mode(xxInmosExtensions)))
      {
	UpdatePosition();
	Message("Identifier used as keyword in Inmos occam 2",xxWarning,Attribute.Position);
	return -1;
      }
      else if (IsUdtToken(pk->Val)&&(!IS_Mode(xxUserDataTypes)))
      {
	UpdatePosition();
	Message("Identifier used as keyword for User Data Types language extension",xxWarning,Attribute.Position);
	return -1;
      }
      else
	return pk->Val;
    }
  }
  return -1;
}

/*}}}*/
/*{{{  static bool IsEmptyLine()*/
static bool IsEmptyLine()
{
  int lidx = idx;
  
  while (line[lidx] == ' ')
    lidx++;
  if (line[lidx] == '\n' || line[lidx] == '\0')
    return (true);
  return (false);
}

/*}}}*/
/*{{{  static bool IsBetweenBrackets()*/
static bool IsBetweenBrackets()
{
  int i;
  for (i=sind;i<llen;i++) { if (line[i]==']') return true; }
  return false;
}
/*}}}*/
/*{{{  static bool IsContinued()*/
static bool IsContinued()
{
  int f = 0;
  int t;

  colon_ended = false;

  while (line[f]==' ') f++;
  if (line[f]=='#') return (false);  
  
  f = llen - 1;
  while (line[f] == ' ' || line[f] == '\n')
  {
    f--;
    if (f<0) return false;
  }
  if (isalnum(line[f]) || line[f] == '.')
  {
    int b = f + 1;

    while (f >= 0 && line[f] != ' ')
      f--;
    f++;
    if (isalpha(line[f]) && isupper(line[f]))
    {
      t = LUKeyword(&line[f], b - f);
      switch(t)
      {
	case SPOC_TOK_SIZE: case SPOC_TOK_REM :
	case SPOC_TOK_IS: case SPOC_TOK_RETYPES : /* Note retypes not in Occam2Ref */
	case SPOC_TOK_FROM:
	case SPOC_TOK_FOR:
	case SPOC_TOK_AFTER :
	case SPOC_TOK_MOSTNEG : case SPOC_TOK_MOSTPOS :
	case SPOC_TOK_AND: case SPOC_TOK_OR: case SPOC_TOK_NOT:
	case SPOC_TOK_BITAND: case SPOC_TOK_BITNOT: case SPOC_TOK_BITOR:
	case SPOC_TOK_ROUND: case SPOC_TOK_TRUNC:
	case SPOC_TOK_MINUS: case SPOC_TOK_PLUS: case SPOC_TOK_TIMES:
	  return (true);
      }
    }
  }
  else
  {
    switch(line[f])
    {
      case '+':
      case '-':
      case '/':
      case '*':
      case '~':
      case '\\':
      case ',':
      case '=':
      case ';':
      case '<':
      case '>':
	return (true);
      case ':':
	colon_ended = true;
    }
  }
  return (false);
}

/*}}}*/
/*{{{  char *fgets_padding_tabs(char *s, int n, FILE *stream,bool *full)*/
char *fgets_padding_tabs(char *s, int n, FILE *stream,bool *full)
{
  int l=0;
  unsigned char c = '\0';
  n = n-tab_size;
  if (feof(stream))
    return NULL;
  else
  {
    while (!feof(stream) && l<(n-1) && c!='\n')
    {
      c=(unsigned char)fgetc(stream);
      
      if (c < ' ')
      {
	switch(c)
	{
	  case '\t':
	    {
	      if (no_tabs) 
	      {
		if (!tab_error) Message("No tabs allowed in this mode",xxError,Attribute.Position);
		tab_error = true;
	      }
	      if (l%tab_size == 0) s[l++] = ' ';
	      while(l%tab_size != 0)       
		s[l++]=' ';
	    }
	    break;
	  case '\n':
	    s[l++]=c; break;
	  case 13:
	  case 26:
	    break;
	  default:
	    MessageI("Invalid character in source",xxWarning,Attribute.Position,xxCharacter,(char *)&c);
	    break;
	}
      }
      else
	s[l++]=c;
    }
    if (feof(stream)) s[--l]='\0'; else s[l++]='\0';
    *full = ((l>=n) && (c!='\n'));
    return s;
  }
}
/*}}}*/
/*{{{  static bool RestIsEmpty(char *l)*/
static bool RestIsEmpty(char *l)
{
  while (true)
  {
    if (*l=='\n') return true; 
    if (*l=='\0') return true; 
    if (*l=='-' && *(l+1)=='-') return true;
    if (*l!=' ') return false;
    l++; 
  }
}
/*}}}*/
/*{{{  static int GetLine()*/
static int GetLine()
{
  bool outside_string = true ;
  int oldlen = 0;
  bool full = false;
  EndTokenMatcher();
  nolines = 0;
  llen = 0;
  

  do
  {
    nolines++;
    if (fgets_padding_tabs(&line[llen], lineExtent - llen, infile,&full) == NULL && nolines==1)
    { 
      state = Eof;
      return (Eof);
    }
    llen += strlen(&line[llen]);
    while (full)
    {
      line = GrowCompilerArray(line, &lineExtent, sizeof(*line));
      fgets_padding_tabs(&line[llen], lineExtent - llen, infile,&full);
      llen += strlen(&line[llen]);
    }          

    if (nolines == 1) /* Don't mess with # lines */
    {
      int i = 0;
      while(line[i] == ' ') ++i;
      if (line[i] == '#') break;
    }

    /*{{{  goes through new bit of string looking for comments and continuations*/
    {
      int i;
    
      for (i = oldlen; i < llen; i++)
      {
	if (line[i] == '"') outside_string = !outside_string ;
    
	else if (outside_string)
	{  
	  if (line[i] == '-' && line[i + 1] == '-')
	  {
	    line[i++] = '\n';
	    line[i] = 0;
	    llen = i;
	    break;
	  }
	  if (line[i] == '\'')
	  {
	    if (line[i+1] == '*')
	    {
	      if (line[i+2] == '#') i+=2;
	      else i++;
	    }
	    i+=2;
	  }
	}  
	else
	{  
	  if (line[i]=='*')
	  {
	    if (line[i+1]=='*') i++;
	    else if (line[i+1]=='"') i++;
	    else if (RestIsEmpty(&line[i+1]))
	    {
	      i++;
	      line[i++]='\n';
	      line[i] = 0;
	      llen = i; 
	      break;
	    }
	  }
	}  
    
      }
      oldlen = llen;
    }
    /*}}}*/
  } while (llen >0 && IsContinued());

#ifdef YYDEBUG
  if (ldebug)  fprintf(stderr,"%s",line);
#endif
  return (-1);
}

/*}}}*/
/*{{{  static int HexDigit(int c)*/
static int HexDigit(int c)
{
  if (c>='0' && c<='9')
    return c - '0' ;
  else if ((c>='A') && (c<='F'))
    return c - 'A' + 10 ;
  else
    {
      Message("Invalid hexadecimal character",xxError,Attribute.Position);
      return 0 ;
    }
}
/*}}}*/
/*{{{  static int MapEscapedCharacter (char *text, int len, char *cout)*/
static int MapEscapedCharacter (char *text, int len, char *cout)
{  
  if (len < 2 || text[0] != '*')
    Message("Invalid escaped character sequence",xxError,Attribute.Position);

  switch (text[1])
  {
    case 'c':
    case 'C':   *cout = 13 ;
		return 2 ;
    case 'n':
    case 'N':	*cout = 10 ;
		return 2 ;
    case 't':
    case 'T':	*cout = '\t' ;
		return 2 ;
    case 's':
    case 'S':	*cout = ' ' ;
		return 2 ;

    case '\'':
    case '"':
    case '*':   *cout = text[1] ;
		return 2 ;
    
    case '#':	if (len < 4)
		  Message("Invalid escaped character sequence",xxError,Attribute.Position);
		else
		{
		  *cout = (HexDigit(text[2]) * 16) + HexDigit(text[3]) ;
		  return 4 ;
		}
		
    default:	{
		  Message("Invalid escaped character",xxWarning,Attribute.Position); 
		  *cout = text[1] ;
		  return 2 ;
		}
  }
}
/*}}}*/
/*{{{  static void CalculateIndentation()*/
static void CalculateIndentation()
{
    for (; idx < valofs[valofi]; idx++)
      if (line[idx] != ' ')
      {
	UpdatePosition();
	Message("Incorrect indentation", xxError, Attribute.Position);
	break;
      }
      else
	sind++;

    while (line[idx] == ' ' && line[idx + 1] == ' ')
    {    
      indent++;
      idx += 2;
      sind += 2;
    }
    UpdatePosition();
    if (line[idx] == ' ' && line[idx + 1] != ' ')
    {  
      Attribute.Position.Column++;
      Message("Incorrect indentation", xxError, Attribute.Position);
      idx++;
      sind++;
    }  

}
/*}}}*/

static void UseModule(char *name, int length)
{
  const int mode = ExtnModes | BIT_Mode(xxPrototype);
  int stem = length;
  char *module;

  while (stem > 0 && name[stem - 1] != '.')
    stem--;
  stem = stem == 0 ? length : stem - 1;

  if (length - stem == 4 && memcmp(name + stem, ".lib", 4) == 0 &&
      EnterInclude(PutString(name, length), mode))
    return;

  module = malloc(stem + sizeof ".t");
  if (!module)
  {
    Message("Out of heap", xxFatal, Attribute.Position);
    return;
  }
  memcpy(module, name, stem);
  memcpy(module + stem, ".t", sizeof ".t");
  if (!EnterInclude(PutString(module, stem + 2), mode))
    Message("Could not open #USE file ", xxError, Attribute.Position);
  free(module);
}

/* A hash can start a directive or a hexadecimal literal. */
static int ScanDirective(void)
{
  char *name = line + idx + 1;
  bool use = strncmp(name, "USE", 3) == 0;

  if (use || strncmp(name, "INCLUDE", 7) == 0)
  {
    char *start = strchr(name, '"');
    char *end = start ? strchr(start + 1, '"') : NULL;

    UpdatePosition();
    if (!end || end == start + 1)
      Message("Expected quoted filename", xxError, Attribute.Position);
    else if (use)
      UseModule(start + 1, end - start - 1);
    else if (!EnterInclude(PutString(start + 1, end - start - 1), ExtnModes))
      Message("Could not open #INCLUDE file ", xxFatal, Attribute.Position);
    state = Start;
    return -1;
  }

  if (strncmp(name, "COMMENT", 7) == 0)
  {
    state = Start;
    return -1;
  }

  if (strncmp(name, "PRAGMA", 6) == 0 || strncmp(name, "OPTION", 6) == 0)
  {
    UpdatePosition();
    Message("Ignored Compiler Directive", xxWarning, Attribute.Position);
    state = Start;
    return -1;
  }

  if (firsttok && (*name == 'C' || *name == 'H'))
  {
    if (IS_Mode(xxCDirectives))
    {
      idx += 2;
      state = DoCStr;
      return *name == 'C' ? SPOC_TOK_HASHC : SPOC_TOK_HASHH;
    }

    UpdatePosition();
    Message("In mode which ignores C compiler directives", xxWarning, Attribute.Position);
    if (*name == 'C')
    {
      state = DoEol;
      return SPOC_TOK_SKIP;
    }
    state = Start;
    return -1;
  }
  return MATCH_INVALID;
}

/*{{{  int GetToken() */
int GetToken(void)
{
  int tok = -1;
  
  sind = idx;    

  while (tok < 0)
  {
    switch (state)
    {
      /*{{{  case Start:*/
      case Start:
      {
	yylineno+=nolines;
	GetLine(); 
	if (state == Eof)
	  break;
	idx = 0; sind = 0; indent = 0;
	firsttok=true;
	if (!IsEmptyLine())
	{    
	  CalculateIndentation();
	  state = Rest;
	}    
	break;
      }
      /*}}}*/
      /*{{{  case Rest:*/
      case Rest:
      {
        int length;

        if (curind > indent)
        {
          curind--;
          tok = SPOC_TOK_END;
          break;
        }
        if (curind < indent)
        {
          curind++;
          tok = SPOC_TOK_BEGIN;
          break;
        }

        if (idx >= llen)
        {
          tok = SPOC_TOK_EOL;
          state = Start;
          break;
        }

        if (line[idx] == '#')
        {
          tok = ScanDirective();
          if (tok != MATCH_INVALID)
            break;
        }

        tok = MatchToken(line + idx, llen - idx, &length);
        idx += length;
        switch (tok)
        {
          case MATCH_SPACE:
            sind = idx;
            tok = -1;
            break;
          case MATCH_COMMENT:
            state = DoEol;
            tok = -1;
            break;
          case SPOC_TOK_ID:
            tok = LUKeyword(line + sind, length);
            if (tok == SPOC_TOK_ASM || tok == SPOC_TOK_GUY)
            {
              UpdatePosition();
              Message("Ignoring assembler directives", xxWarning, Attribute.Position);
              state = IgnoreIndentedTextEol;
              tok = SPOC_TOK_SKIP;
            }
            else if (tok < 0)
              tok = SPOC_TOK_ID;
            break;
          case MATCH_BAD_CHARACTER:
            UpdatePosition();
            Message("Badly formed character constant", xxError, Attribute.Position);
            tok = SPOC_TOK_CHCON;
            break;
          case MATCH_UNTERMINATED_CHARACTER:
            UpdatePosition();
            Message("Unterminated character constant, skipping rest of line", xxError, Attribute.Position);
            state = DoEol;
            tok = -1;
            break;
          case MATCH_UNTERMINATED_STRING:
            UpdatePosition();
            Message("Unterminated string constant, skipping rest of line", xxError, Attribute.Position);
            state = DoEol;
            tok = SPOC_TOK_STR;
            break;
          case MATCH_INVALID:
            UpdatePosition();
            Message("Invalid character", xxError, Attribute.Position);
            sind = idx;
            tok = -1;
            break;
        }
        break;
      }
      /*}}}*/
      /*{{{  case Eof:*/
      case Eof:
      {
	/* do we have some indentation to adjust for ... */
	if (curind > 0)
	{    
	  curind--;
	  tok = SPOC_TOK_END;
	}    
	else if (inclevel > 0)
	{    
	  CloseInclude(file[inclevel].ptr);
	  inclevel--;
	  curind = file[inclevel].indent;
	  indent = file[inclevel].indent;
	  yylineno = file[inclevel].line; nolines = 0;
	  infile = file[inclevel].ptr;
	  ExtnModes = file[inclevel].mode;
	  state = Start;
	}    
	else 
	  tok = 0;
	     
	break;
      }
      /*}}}*/
      /*{{{  case DoEol:*/
      case DoEol:
	state = Start;
	tok = SPOC_TOK_EOL;
	break;
      /*}}}*/
      case DoCStr:
	sind = idx;
	while (idx < llen && line[idx] != '\n') idx++;
	if (idx < llen) idx++;
	tok = SPOC_TOK_CSTR;
	state = DoEol;
	break;
      case IgnoreIndentedTextEol:
	state = IgnoreIndentedText;
	tok = SPOC_TOK_EOL;
	break;
      case IgnoreIndentedText:
	yylineno+=nolines;
	GetLine();
	if (state == Eof)
	  break;
	idx = 0; sind = 0; indent = 0;
	if (!IsEmptyLine())
	{
	  CalculateIndentation();
	  if (indent<=curind)
	    state=Rest;
	}            
	break;
    }
    UpdatePosition();
  }
  /*{{{  setup yytext yylen*/
  if (idx > sind)
  {
    int i;

    while (idx - sind >= textExtent)
      yytext = GrowCompilerArray(yytext, &textExtent, sizeof(*yytext));

    if (tok!=SPOC_TOK_STR)
    {
      yylen = idx - sind;
      for (i = 0; i < yylen; i++)
      {
	yytext[i] = line[sind + i];
      }
    }
    else
    {
      yylen=0;
      for (i = 0; i < idx-sind; i++)
      {
	if (line[sind+i]=='*' && line[sind+i+1]=='\n')
	{
	  i++;
	  while (line[sind+i]==' ' || line[sind+i]=='\n') i++;
	  if (line[sind+i]!='*') Message("Expected continuation * in string constant",xxError,Attribute.Position); 
	}
	else
	  yytext[yylen++] = line[sind+i];
      }
    }  
    yytext[yylen] = '\0';
  }
  else
  {
    yylen = 0;
    yytext[0] = '\0';
  }
  /*}}}*/

  /*{{{  setup token attributes*/
  switch (tok)
  {
  case SPOC_TOK_LSB : between_brackets = IsBetweenBrackets(); break;
  case SPOC_TOK_RSB : between_brackets = false; break;
  case SPOC_TOK_COMMA :
    /*{{{  */
    if (colon_ended && (!between_brackets)) tok = SPOC_TOK_DECLCOMMA;
    break;
    /*}}}*/
  case SPOC_TOK_STR:
    /*{{{  */
    {
      char *temp,*t ;
    
      if ((temp=malloc((yylen==0)?1:yylen+1)) == NULL)
	Message("Out of heap",xxError,Attribute.Position);
      else
      {
	int i = 1 ;
	t=temp;
	   
	while (i<yylen-1)
	{  
	  if (yytext[i] == '*' && (state!=DoEol))
	    i += MapEscapedCharacter (&yytext[i],yylen-1-i,t) ;
	  else
	    *t = yytext[i++] ;
	  t++ ;
	}  
	   
	Attribute.Value.String = PutString(temp, t-temp);
	   
	free(temp) ;
      }
    }
      
    break;
    /*}}}*/
  case SPOC_TOK_CSTR:
    {
      int end = yylen;
      if (end > 0 && yytext[end - 1] == '\n')
        end--;
      Attribute.Value.String = PutString(yytext + 1, end > 0 ? end - 1 : 0);
    }
    break;

  case SPOC_TOK_HEXNUMBER:
    if (IS_Mode(xxSupportINT64))
    {
  #ifdef SUPPORT_INT64
      tInt val = 0;
      int i = 1 ;
	 
      while (i<yylen)
      {
	val = (val << 4) + (isdigit(yytext[i]) ? (yytext[i++]-'0') : (toupper(yytext[i++]) - 'A' + 10));
      }
      if (yylen > 17) Message("Hex constant too large",xxError,Attribute.Position);
      Attribute.Value.Number = val;
  #else
      Message("Internal Error - Scanner - INT64",xxFatal,NoPosition);
  #endif
    }
    else
      sscanf(&yytext[1], "%X", (unsigned int *)&Attribute.Value.Number);
    
    break;
  
  case SPOC_TOK_NUMBER:
    if (IS_Mode(xxSupportINT64))
    {
  #ifdef SUPPORT_INT64
      tInt val = 0;
      int i = 0;
      tInt max = 0x7fffffffffffffffLL;
	 
      while (i<yylen)
      {
	if (val >= max/10) Message("INT constant too large",xxError,Attribute.Position);
	val = (val * 10) + (yytext[i++] - '0');
      }
      Attribute.Value.Number = val;
  #else 
      Message("Internal Error - Scanner - INT64",xxFatal,NoPosition);
  #endif
    }
    else
      Attribute.Value.Number = atoi(yytext);
    
    break;
    
  case SPOC_TOK_RNUMBER:
    /*{{{  */
    Attribute.Value.RNumber.n = atof(yytext);
    Attribute.Value.RNumber.p = yylen - 2;
    break;
    /*}}}*/
  case SPOC_TOK_CHCON:
    /*{{{  */
    if (yylen == 3)
      Attribute.Value.Char = yytext[1];
    else
      MapEscapedCharacter (&yytext[1],yylen-2,&Attribute.Value.Char) ;
    break ;
    /*}}}*/
  case SPOC_TOK_ID:
    /*{{{  */
    {
      tSymbol S;
      Attribute.Value.Ident = MakeIdent(yytext, yylen);
      S = LookupSymbolWithNoFail(Attribute.Value.Ident);
      if (Tree_IsType(SymbolKind(S),kDeclType)) tok = SPOC_TOK_TYPEID;
    }
    break;
    /*}}}*/
  }
  /*}}}*/

  if (tok!=SPOC_TOK_BEGIN && tok!=SPOC_TOK_END) firsttok = false;
  lasttok = tok;
/*{{{  DEBUG token */
#ifdef YYDEBUG
if (ldebug)
{
  fprintf(stderr, "DEBUG: at %2d,%2d (VD:I=%d:%d,L=%d,CE=%c) token is %3d ",
     Attribute.Position.Line, Attribute.Position.Column, valofi, valofs[valofi],llen,(colon_ended)?'T':'F',tok);
  switch (tok)
  {
  case SPOC_TOK_BEGIN:
    fprintf(stderr, "BEGIN\n");
    break;
  case SPOC_TOK_END:
    fprintf(stderr, "END\n");
    break;
  case SPOC_TOK_EOL:
    fprintf(stderr, "EOL\n");
    break;
  case SPOC_TOK_ID:
    fprintf(stderr, "ID:<%s>\n", yytext);
    break;
  case SPOC_TOK_NUMBER:
    fprintf(stderr,"NUMBER:<%s>\n",yytext);
    break;
  case SPOC_TOK_RNUMBER:
    fprintf(stderr,"RNUMBER:<%s>\n",yytext);
    break;
  case SPOC_TOK_CHCON:
    fprintf(stderr,"CHCON:<%s>\n",yytext);
    break;
  case SPOC_TOK_STR:
    fprintf(stderr,"STR:<%s>\n",yytext);
    break;
  case SPOC_TOK_TYPEID:
    fprintf(stderr,"TYPEID:<%s>\n",yytext);
    break;
  default:
    fprintf(stderr, "<%s>\n", yytext);
    break;
  }
}
#endif
/*}}}*/
  return (tok);
}

/*}}}*/
