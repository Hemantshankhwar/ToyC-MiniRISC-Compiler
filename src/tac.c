#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "tac.h"

/* ---- internal state ---- */
static TACInstr *tac_head = NULL;
static TACInstr *tac_tail = NULL;
static int temp_count = 0;
static int label_count = 0;

/* ---- helpers ---- */
static char *new_temp(void) {
    char buf[16];
    snprintf(buf, sizeof(buf), "t%d", ++temp_count);
    return strdup(buf);
}

static char *new_label(void) {
    char buf[16];
    snprintf(buf, sizeof(buf), "L%d", ++label_count);
    return strdup(buf);
}

static TACInstr *make_instr(const char *op, const char *arg1,
                            const char *arg2, const char *result) {
    TACInstr *i = (TACInstr *)calloc(1, sizeof(TACInstr));
    if (op)     i->op     = strdup(op);
    if (arg1)   i->arg1   = strdup(arg1);
    if (arg2)   i->arg2   = strdup(arg2);
    if (result) i->result = strdup(result);
    return i;
}

static void emit(TACInstr *instr) {
    if (!tac_head) { tac_head = tac_tail = instr; }
    else           { tac_tail->next = instr; tac_tail = instr; }
}

static const char *op_char_to_str(int op) {
    switch (op) {
        case '+': return "+";
        case '-': return "-";
        case '*': return "*";
        case '/': return "/";
        case '<': return "<";
        case '>': return ">";
        case 'e': return "==";
        case 'n': return "!=";
        default:  return "?";
    }
}

/* ---- recursive TAC generation ---- */
/* Returns the name of the temp/var holding the result of expr, or NULL for stmts */
static char *gen(ASTNode *node);

static char *gen_expr(ASTNode *node) {
    if (!node) return NULL;

    switch (node->type) {
    case NODE_NUM: {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d", node->value);
        char *t = new_temp();
        emit(make_instr("=", buf, NULL, t));
        return t;
    }
    case NODE_ID:
        return strdup(node->name);

    case NODE_BINOP: {
        char *l = gen_expr(node->left);
        char *r = gen_expr(node->right);
        char *t = new_temp();
        emit(make_instr(op_char_to_str(node->op), l, r, t));
        free(l); free(r);
        return t;
    }
    default:
        return NULL;
    }
}

static void gen_stmt(ASTNode *node);

static void gen_stmt(ASTNode *node) {
    if (!node) return;

    switch (node->type) {
    case NODE_PROGRAM:
        gen_stmt(node->left);
        break;

    case NODE_DECL:
        /* declarations don't produce TAC */
        break;

    case NODE_ASSIGN: {
        char *rhs = gen_expr(node->left);
        emit(make_instr("=", rhs, NULL, node->name));
        free(rhs);
        break;
    }

    case NODE_IF: {
        char *cond = gen_expr(node->cond);
        char *l_else = new_label();
        char *l_end  = new_label();

        if (node->right) {
            /* if-else */
            emit(make_instr("if_false", cond, NULL, l_else));
            gen_stmt(node->left);
            emit(make_instr("goto", NULL, NULL, l_end));
            emit(make_instr("label", NULL, NULL, l_else));
            gen_stmt(node->right);
            emit(make_instr("label", NULL, NULL, l_end));
        } else {
            /* if without else */
            emit(make_instr("if_false", cond, NULL, l_end));
            gen_stmt(node->left);
            emit(make_instr("label", NULL, NULL, l_end));
        }
        free(cond); free(l_else); free(l_end);
        break;
    }

    case NODE_WHILE: {
        char *l_start = new_label();
        char *l_end   = new_label();
        emit(make_instr("label", NULL, NULL, l_start));
        char *cond = gen_expr(node->cond);
        emit(make_instr("if_false", cond, NULL, l_end));
        gen_stmt(node->body);
        emit(make_instr("goto", NULL, NULL, l_start));
        emit(make_instr("label", NULL, NULL, l_end));
        free(cond); free(l_start); free(l_end);
        break;
    }

    case NODE_FOR: {
        /* for (init; cond; update) body  -->  init; while(cond) { body; update; } */
        char *l_start = new_label();
        char *l_end   = new_label();
        gen_stmt(node->init);
        emit(make_instr("label", NULL, NULL, l_start));
        char *cond = gen_expr(node->cond);
        emit(make_instr("if_false", cond, NULL, l_end));
        gen_stmt(node->body);
        gen_stmt(node->update);
        emit(make_instr("goto", NULL, NULL, l_start));
        emit(make_instr("label", NULL, NULL, l_end));
        free(cond); free(l_start); free(l_end);
        break;
    }

    case NODE_STMTLIST:
        gen_stmt(node->left);
        return;  /* don't walk ->next again */

    default:
        break;
    }

    /* walk sibling chain */
    if (node->next)
        gen_stmt(node->next);
}

/* ---- public API ---- */
TACInstr *generate_tac(ASTNode *root) {
    tac_head = tac_tail = NULL;
    temp_count = 0;
    label_count = 0;
    gen_stmt(root);
    return tac_head;
}

TACInstr *tac_get_head(void) {
    return tac_head;
}

void print_tac(TACInstr *head, FILE *fp) {
    for (TACInstr *i = head; i; i = i->next) {
        if (i->op && strcmp(i->op, "label") == 0) {
            fprintf(fp, "%s:\n", i->result);
        } else if (i->op && strcmp(i->op, "goto") == 0) {
            fprintf(fp, "  goto %s\n", i->result);
        } else if (i->op && strcmp(i->op, "if_false") == 0) {
            fprintf(fp, "  if_false %s goto %s\n", i->arg1, i->result);
        } else if (i->op && strcmp(i->op, "=") == 0) {
            fprintf(fp, "  %s = %s\n", i->result, i->arg1);
        } else if (i->arg2) {
            fprintf(fp, "  %s = %s %s %s\n", i->result, i->arg1, i->op, i->arg2);
        } else {
            fprintf(fp, "  %s = %s\n", i->result, i->arg1 ? i->arg1 : "??");
        }
    }
}

void free_tac(TACInstr *head) {
    TACInstr *cur = head;
    while (cur) {
        TACInstr *tmp = cur;
        cur = cur->next;
        free(tmp->op);
        free(tmp->arg1);
        free(tmp->arg2);
        free(tmp->result);
        free(tmp);
    }
}
