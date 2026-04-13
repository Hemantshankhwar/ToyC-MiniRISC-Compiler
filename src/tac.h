#ifndef TAC_H
#define TAC_H

#include "ast.h"

/* Three Address Code instruction */
typedef struct TACInstr {
    char *op;       /* "+", "-", "*", "/", "<", ">", "==", "!=",
                       "=", "goto", "if_false", "label", "param" */
    char *arg1;
    char *arg2;     /* may be NULL */
    char *result;   /* destination temp, variable, or label */
    struct TACInstr *next;
} TACInstr;

/* Generate TAC from AST. Returns head of linked list. */
TACInstr *generate_tac(ASTNode *root);

/* Print TAC list to file/stdout */
void print_tac(TACInstr *head, FILE *fp);

/* Free entire TAC list */
void free_tac(TACInstr *head);

/* Get the TAC list head (for optimizer) */
TACInstr *tac_get_head(void);

#endif
