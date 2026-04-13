#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "symtab.h"
#include "semantic.h"

static int error_count;
static FILE *out_fp;

static void sem_error(const char *msg) {
    fprintf(stderr, "Semantic error: %s\n", msg);
    if (out_fp) fprintf(out_fp, "ERROR: %s\n", msg);
    error_count++;
}

/* Forward declaration */
static void check_node(ASTNode *node);

static void check_expr(ASTNode *node) {
    if (!node) return;
    switch (node->type) {
    case NODE_ID: {
        if (!sym_lookup(node->name)) {
            char buf[256];
            snprintf(buf, sizeof(buf), "Undeclared variable '%s'", node->name);
            sem_error(buf);
        }
        break;
    }
    case NODE_NUM:
        break;
    case NODE_BINOP:
        check_expr(node->left);
        check_expr(node->right);
        break;
    default:
        break;
    }
}

static void check_node(ASTNode *node) {
    if (!node) return;

    switch (node->type) {
    case NODE_PROGRAM:
        check_node(node->left);
        break;

    case NODE_DECL:
        for (ASTNode *id = node->left; id; id = id->next) {
            if (sym_lookup(id->name)) {
                char buf[256];
                snprintf(buf, sizeof(buf), "Duplicate declaration of variable '%s'", id->name);
                sem_error(buf);
            } else {
                sym_insert(id->name, "int", 0);
            }
        }
        break;

    case NODE_ASSIGN:
        if (!sym_lookup(node->name)) {
            char buf[256];
            snprintf(buf, sizeof(buf), "Assignment to undeclared variable '%s'", node->name);
            sem_error(buf);
        }
        check_expr(node->left);
        break;

    case NODE_IF:
        check_expr(node->cond);
        check_node(node->left);    /* then */
        check_node(node->right);   /* else */
        break;

    case NODE_WHILE:
        check_expr(node->cond);
        check_node(node->body);
        break;

    case NODE_FOR:
        check_node(node->init);
        check_expr(node->cond);
        check_node(node->update);
        check_node(node->body);
        break;

    case NODE_STMTLIST:
        check_node(node->left);
        return;   /* don't follow ->next, already walked via left's chain */

    default:
        break;
    }

    /* walk sibling list */
    if (node->next)
        check_node(node->next);
}

int analyze_semantics(ASTNode *root, FILE *fp) {
    error_count = 0;
    out_fp = fp;
    sym_init();

    check_node(root);

    if (fp) {
        fprintf(fp, "\n--- Symbol Table ---\n");
        sym_print(fp);
    }
    printf("\n  --- Symbol Table ---\n");
    sym_print(stdout);

    if (error_count == 0) {
        printf("\n  Semantic analysis passed. No errors.\n");
        if (fp) fprintf(fp, "\nSemantic analysis passed. No errors.\n");
    } else {
        printf("\n  Semantic analysis found %d error(s).\n", error_count);
        if (fp) fprintf(fp, "\nSemantic analysis found %d error(s).\n", error_count);
    }
    return error_count;
}
