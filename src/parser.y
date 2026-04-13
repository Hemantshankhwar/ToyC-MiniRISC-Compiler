%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

/* provided by flex */
extern int yylex(void);
extern int yylineno;
extern FILE *yyin;

void yyerror(const char *s);

/* root of AST – set after successful parse */
ASTNode *ast_root = NULL;
%}

%union {
    int    ival;
    char  *sval;
    struct ASTNode *node;
}

/* keyword / punctuation tokens */
%token INT_KW IF ELSE WHILE FOR
%token SEMI COMMA ASSIGN
%token LPAREN RPAREN LBRACE RBRACE
%token PLUS MINUS STAR SLASH
%token LT GT EQ NEQ

/* tokens carrying values */
%token <ival> NUMBER
%token <sval> ID

/* non-terminal types */
%type <node> program decl_list stmt_list declaration id_list
%type <node> statement assign_stmt if_stmt while_stmt for_stmt block
%type <node> expression arith_expr term factor
%type <node> for_assign

/* resolve dangling-else by giving ELSE higher precedence */
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%%

program
    : decl_list stmt_list {
        ASTNode *prog = (ASTNode *)calloc(1, sizeof(ASTNode));
        prog->type = NODE_PROGRAM;
        prog->left = append_node($1, $2);   /* chain decls then stmts */
        ast_root = prog;
    }
    | stmt_list {
        ASTNode *prog = (ASTNode *)calloc(1, sizeof(ASTNode));
        prog->type = NODE_PROGRAM;
        prog->left = $1;
        ast_root = prog;
    }
    | decl_list {
        ASTNode *prog = (ASTNode *)calloc(1, sizeof(ASTNode));
        prog->type = NODE_PROGRAM;
        prog->left = $1;
        ast_root = prog;
    }
    ;

decl_list
    : declaration               { $$ = $1; }
    | decl_list declaration     { $$ = append_node($1, $2); }
    ;

declaration
    : INT_KW id_list SEMI       { $$ = make_decl_node($2); }
    ;

id_list
    : ID                        { $$ = make_id_node($1); free($1); }
    | id_list COMMA ID          { $$ = append_node($1, make_id_node($3)); free($3); }
    ;

stmt_list
    : statement                 { $$ = $1; }
    | stmt_list statement       { $$ = append_node($1, $2); }
    ;

statement
    : assign_stmt               { $$ = $1; }
    | if_stmt                   { $$ = $1; }
    | while_stmt                { $$ = $1; }
    | for_stmt                  { $$ = $1; }
    | block                     { $$ = $1; }
    ;

block
    : LBRACE stmt_list RBRACE   { $$ = make_stmtlist_node($2); }
    | LBRACE RBRACE             { $$ = make_stmtlist_node(NULL); }
    ;

assign_stmt
    : ID ASSIGN expression SEMI { $$ = make_assign_node($1, $3); free($1); }
    ;

/* for-loop assignments (no trailing semicolon) */
for_assign
    : ID ASSIGN expression      { $$ = make_assign_node($1, $3); free($1); }
    ;

if_stmt
    : IF LPAREN expression RPAREN statement %prec LOWER_THAN_ELSE
                                { $$ = make_if_node($3, $5, NULL); }
    | IF LPAREN expression RPAREN statement ELSE statement
                                { $$ = make_if_node($3, $5, $7); }
    ;

while_stmt
    : WHILE LPAREN expression RPAREN statement
                                { $$ = make_while_node($3, $5); }
    ;

for_stmt
    : FOR LPAREN for_assign SEMI expression SEMI for_assign RPAREN statement
                                { $$ = make_for_node($3, $5, $7, $9); }
    ;

expression
    : arith_expr                { $$ = $1; }
    | arith_expr LT arith_expr { $$ = make_binop_node('<', $1, $3); }
    | arith_expr GT arith_expr { $$ = make_binop_node('>', $1, $3); }
    | arith_expr EQ arith_expr { $$ = make_binop_node('e', $1, $3); }
    | arith_expr NEQ arith_expr{ $$ = make_binop_node('n', $1, $3); }
    ;

arith_expr
    : term                      { $$ = $1; }
    | arith_expr PLUS term      { $$ = make_binop_node('+', $1, $3); }
    | arith_expr MINUS term     { $$ = make_binop_node('-', $1, $3); }
    ;

term
    : factor                    { $$ = $1; }
    | term STAR factor          { $$ = make_binop_node('*', $1, $3); }
    | term SLASH factor         { $$ = make_binop_node('/', $1, $3); }
    ;

factor
    : ID                        { $$ = make_id_node($1); free($1); }
    | NUMBER                    { $$ = make_num_node($1); }
    | LPAREN expression RPAREN  { $$ = $2; }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Syntax error at line %d: %s\n", yylineno, s);
}
