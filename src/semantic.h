#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

/* Run semantic analysis on the AST.
   Returns 0 if no errors, or the count of errors found. */
int analyze_semantics(ASTNode *root, FILE *fp);

#endif
