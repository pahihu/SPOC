%option prefix="spoc_match_" noyywrap nounput noinput nodefault never-interactive

%{
#include "OccamParser.h"
#include "TokenMatcher.h"

static YY_BUFFER_STATE line_buffer;
%}

digit       [0-9]
hex         [0-9a-fA-F]
identifier  [a-zA-Z][a-zA-Z0-9._%]*
real        {digit}+\.({digit}|E[-+]?)*
stringchar  [^"\n*]|\*[^\n]|\*\n[ ]*\*
character   '([^*\n]|\*[^#\n]|\*#{hex}{2})'

%%

[ \n]+               return MATCH_SPACE;
"--".*               return MATCH_COMMENT;
{identifier}         return SPOC_TOK_ID;
{real}               return SPOC_TOK_RNUMBER;
{digit}+             return SPOC_TOK_NUMBER;
"#"{hex}+            return SPOC_TOK_HEXNUMBER;
{character}          return SPOC_TOK_CHCON;
'[^'\n]*'            return MATCH_BAD_CHARACTER;
'[^'\n]*             return MATCH_UNTERMINATED_CHARACTER;
\"({stringchar})*\"   return SPOC_TOK_STR;
\"({stringchar})*\**  return MATCH_UNTERMINATED_STRING;

":="                 return SPOC_TOK_ASSIGN;
"<>"                 return SPOC_TOK_NE;
"<="                 return SPOC_TOK_LE;
">="                 return SPOC_TOK_GE;
"/\\"                return SPOC_TOK_BITAND;
"\\/"                return SPOC_TOK_BITOR;
"><"                 return SPOC_TOK_BITEOR;
"\\"                 return SPOC_TOK_REM;
"<<"                 return SPOC_TOK_LSHIFT;
">>"                 return SPOC_TOK_RSHIFT;
"::"                 return SPOC_TOK_DCOLON;
"["                  return SPOC_TOK_LSB;
"]"                  return SPOC_TOK_RSB;
"?"                  return SPOC_TOK_QUERY;
"!"                  return SPOC_TOK_PLING;
"&"                  return SPOC_TOK_AMPERSAND;
","                  return SPOC_TOK_COMMA;
":"                  return SPOC_TOK_COLON;
"="                  return SPOC_TOK_EQ;
"+"                  return SPOC_TOK_ADD;
"-"                  return SPOC_TOK_SUBTRACT;
"*"                  return SPOC_TOK_MULTIPLY;
"/"                  return SPOC_TOK_DIVIDE;
"~"                  return SPOC_TOK_BITNOT;
"("                  return SPOC_TOK_LP;
")"                  return SPOC_TOK_RP;
"<"                  return SPOC_TOK_LT;
">"                  return SPOC_TOK_GT;
";"                  return SPOC_TOK_SEMICOLON;
.                    return MATCH_INVALID;

%%

void EndTokenMatcher(void)
{
  if (line_buffer) {
    yy_delete_buffer(line_buffer);
    line_buffer = NULL;
  }
}

int MatchToken(const char *line, int remaining, int *length)
{
  int token;

  if (!line_buffer)
    line_buffer = yy_scan_bytes(line, remaining);
  token = yylex();
  *length = yyleng;
  return token;
}
