#ifndef AST_H
#define AST_H

typedef enum {
    NODE_PROGRAM,
    NODE_DECL,
    NODE_ASSIGN,
    NODE_IF,
    NODE_WHILE,
    NODE_FOR,
    NODE_BINOP,
    NODE_ID,
    NODE_NUM,
    NODE_STMTLIST
} NodeType;

typedef struct ASTNode {
    NodeType type;
    char *name;             /* variable name (for ID / DECL / ASSIGN) */
    int value;              /* integer literal (for NUM) */
    int op;                 /* operator character: '+' '-' '*' '/' '<' '>' 'e'(==) 'n'(!=) */
    struct ASTNode *left;   /* left operand / then-branch */
    struct ASTNode *right;  /* right operand / else-branch */
    struct ASTNode *cond;   /* condition (if / while / for) */
    struct ASTNode *body;   /* loop body */
    struct ASTNode *init;   /* for-loop init */
    struct ASTNode *update; /* for-loop update */
    struct ASTNode *next;   /* linked list of stmts / decl ids */
} ASTNode;

ASTNode *make_num_node(int value);
ASTNode *make_id_node(const char *name);
ASTNode *make_binop_node(int op, ASTNode *left, ASTNode *right);
ASTNode *make_assign_node(const char *name, ASTNode *expr);
ASTNode *make_decl_node(ASTNode *id_list);
ASTNode *make_if_node(ASTNode *cond, ASTNode *then_br, ASTNode *else_br);
ASTNode *make_while_node(ASTNode *cond, ASTNode *body);
ASTNode *make_for_node(ASTNode *init, ASTNode *cond, ASTNode *update, ASTNode *body);
ASTNode *make_stmtlist_node(ASTNode *list);
ASTNode *append_node(ASTNode *list, ASTNode *node);

void print_ast(ASTNode *node, int indent, FILE *fp);
void free_ast(ASTNode *node);

#endif
