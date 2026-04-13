%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "parser.tab.h"

extern FILE *token_fp;
extern int yylineno;

static void log_token(const char *type, const char *lexeme) {
    printf("  <%s, \"%s\">\n", type, lexeme);
    if (token_fp)
        fprintf(token_fp, "<%s, \"%s\">\n", type, lexeme);
}
%}

%option noyywrap
%option yylineno

%%

"//".*          { /* single-line comment – skip */ }

"int"           { log_token("INT_KW",  yytext); return INT_KW; }
"if"            { log_token("IF",      yytext); return IF; }
"else"          { log_token("ELSE",    yytext); return ELSE; }
"while"         { log_token("WHILE",   yytext); return WHILE; }
"for"           { log_token("FOR",     yytext); return FOR; }

[a-zA-Z_][a-zA-Z0-9_]* {
    log_token("ID", yytext);
    yylval.sval = strdup(yytext);
    return ID;
}

[0-9]+          {
    log_token("NUMBER", yytext);
    yylval.ival = atoi(yytext);
    return NUMBER;
}

"=="            { log_token("EQ",     yytext); return EQ; }
"!="            { log_token("NEQ",    yytext); return NEQ; }
"<"             { log_token("LT",     yytext); return LT; }
">"             { log_token("GT",     yytext); return GT; }
"="             { log_token("ASSIGN", yytext); return ASSIGN; }
"+"             { log_token("PLUS",   yytext); return PLUS; }
"-"             { log_token("MINUS",  yytext); return MINUS; }
"*"             { log_token("STAR",   yytext); return STAR; }
"/"             { log_token("SLASH",  yytext); return SLASH; }
";"             { log_token("SEMI",   yytext); return SEMI; }
","             { log_token("COMMA",  yytext); return COMMA; }
"("             { log_token("LPAREN", yytext); return LPAREN; }
")"             { log_token("RPAREN", yytext); return RPAREN; }
"{"             { log_token("LBRACE", yytext); return LBRACE; }
"}"             { log_token("RBRACE", yytext); return RBRACE; }

[ \t\r\n]+      { /* whitespace – skip */ }

.               { fprintf(stderr, "Lexical error at line %d: unexpected character '%s'\n", yylineno, yytext); }

%%
