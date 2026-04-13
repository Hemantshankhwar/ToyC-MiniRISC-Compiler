#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

/* ---- helpers ---- */
static ASTNode *alloc_node(NodeType type) {
    ASTNode *n = (ASTNode *)calloc(1, sizeof(ASTNode));
    if (!n) { fprintf(stderr, "Out of memory\n"); exit(1); }
    n->type = type;
    return n;
}

static char *dup_str(const char *s) {
    char *d = strdup(s);
    if (!d) { fprintf(stderr, "Out of memory\n"); exit(1); }
    return d;
}

/* ---- constructors ---- */
ASTNode *make_num_node(int value) {
    ASTNode *n = alloc_node(NODE_NUM);
    n->value = value;
    return n;
}

ASTNode *make_id_node(const char *name) {
    ASTNode *n = alloc_node(NODE_ID);
    n->name = dup_str(name);
    return n;
}

ASTNode *make_binop_node(int op, ASTNode *left, ASTNode *right) {
    ASTNode *n = alloc_node(NODE_BINOP);
    n->op = op;
    n->left = left;
    n->right = right;
    return n;
}

ASTNode *make_assign_node(const char *name, ASTNode *expr) {
    ASTNode *n = alloc_node(NODE_ASSIGN);
    n->name = dup_str(name);
    n->left = expr;   /* RHS expression */
    return n;
}

ASTNode *make_decl_node(ASTNode *id_list) {
    ASTNode *n = alloc_node(NODE_DECL);
    n->left = id_list;  /* linked list of ID nodes via ->next */
    return n;
}

ASTNode *make_if_node(ASTNode *cond, ASTNode *then_br, ASTNode *else_br) {
    ASTNode *n = alloc_node(NODE_IF);
    n->cond = cond;
    n->left = then_br;    /* then branch */
    n->right = else_br;   /* else branch (may be NULL) */
    return n;
}

ASTNode *make_while_node(ASTNode *cond, ASTNode *body) {
    ASTNode *n = alloc_node(NODE_WHILE);
    n->cond = cond;
    n->body = body;
    return n;
}

ASTNode *make_for_node(ASTNode *init, ASTNode *cond, ASTNode *update, ASTNode *body) {
    ASTNode *n = alloc_node(NODE_FOR);
    n->init = init;
    n->cond = cond;
    n->update = update;
    n->body = body;
    return n;
}

ASTNode *make_stmtlist_node(ASTNode *list) {
    ASTNode *n = alloc_node(NODE_STMTLIST);
    n->left = list;  /* head of linked list */
    return n;
}

ASTNode *append_node(ASTNode *list, ASTNode *node) {
    if (!list) return node;
    ASTNode *cur = list;
    while (cur->next) cur = cur->next;
    cur->next = node;
    return list;
}

/* ---- pretty-printer ---- */
static const char *op_to_str(int op) {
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

static void indent(int level, FILE *fp) {
    for (int i = 0; i < level; i++) fprintf(fp, "  ");
}

void print_ast(ASTNode *node, int level, FILE *fp) {
    if (!node) return;
    indent(level, fp);

    switch (node->type) {
    case NODE_PROGRAM:
        fprintf(fp, "PROGRAM\n");
        print_ast(node->left, level + 1, fp);   /* decl+stmt list */
        break;
    case NODE_DECL:
        fprintf(fp, "DECL int:");
        for (ASTNode *id = node->left; id; id = id->next)
            fprintf(fp, " %s", id->name);
        fprintf(fp, "\n");
        break;
    case NODE_ASSIGN:
        fprintf(fp, "ASSIGN %s =\n", node->name);
        print_ast(node->left, level + 1, fp);
        break;
    case NODE_IF:
        fprintf(fp, "IF\n");
        indent(level + 1, fp); fprintf(fp, "COND:\n");
        print_ast(node->cond, level + 2, fp);
        indent(level + 1, fp); fprintf(fp, "THEN:\n");
        print_ast(node->left, level + 2, fp);
        if (node->right) {
            indent(level + 1, fp); fprintf(fp, "ELSE:\n");
            print_ast(node->right, level + 2, fp);
        }
        break;
    case NODE_WHILE:
        fprintf(fp, "WHILE\n");
        indent(level + 1, fp); fprintf(fp, "COND:\n");
        print_ast(node->cond, level + 2, fp);
        indent(level + 1, fp); fprintf(fp, "BODY:\n");
        print_ast(node->body, level + 2, fp);
        break;
    case NODE_FOR:
        fprintf(fp, "FOR\n");
        indent(level + 1, fp); fprintf(fp, "INIT:\n");
        print_ast(node->init, level + 2, fp);
        indent(level + 1, fp); fprintf(fp, "COND:\n");
        print_ast(node->cond, level + 2, fp);
        indent(level + 1, fp); fprintf(fp, "UPDATE:\n");
        print_ast(node->update, level + 2, fp);
        indent(level + 1, fp); fprintf(fp, "BODY:\n");
        print_ast(node->body, level + 2, fp);
        break;
    case NODE_BINOP:
        fprintf(fp, "BINOP %s\n", op_to_str(node->op));
        print_ast(node->left, level + 1, fp);
        print_ast(node->right, level + 1, fp);
        break;
    case NODE_ID:
        fprintf(fp, "ID(%s)\n", node->name);
        break;
    case NODE_NUM:
        fprintf(fp, "NUM(%d)\n", node->value);
        break;
    case NODE_STMTLIST:
        fprintf(fp, "BLOCK\n");
        print_ast(node->left, level + 1, fp);
        break;
    }

    /* print next sibling at same level (for statement lists) */
    if (node->next && node->type != NODE_ID)
        print_ast(node->next, level, fp);
}

void free_ast(ASTNode *node) {
    if (!node) return;
    free_ast(node->left);
    free_ast(node->right);
    free_ast(node->cond);
    free_ast(node->body);
    free_ast(node->init);
    free_ast(node->update);
    free_ast(node->next);
    free(node->name);
    free(node);
}
