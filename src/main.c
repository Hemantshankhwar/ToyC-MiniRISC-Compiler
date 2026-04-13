#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include "ast.h"
#include "symtab.h"
#include "semantic.h"
#include "tac.h"
#include "optimizer.h"
#include "codegen.h"

/* provided by flex/bison */
extern FILE *yyin;
extern int yyparse(void);
extern ASTNode *ast_root;

/* token log file – used by lexer.l */
FILE *token_fp = NULL;

static void ensure_dir(const char *path) {
    struct stat st;
    if (stat(path, &st) == -1) {
        mkdir(path, 0755);
    }
}

static FILE *open_output(const char *name) {
    FILE *fp = fopen(name, "w");
    if (!fp) { fprintf(stderr, "Cannot open %s: %s\n", name, strerror(errno)); exit(1); }
    return fp;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <source.tc>\n", argv[0]);
        return 1;
    }

    FILE *src = fopen(argv[1], "r");
    if (!src) { fprintf(stderr, "Cannot open %s\n", argv[1]); return 1; }
    yyin = src;

    ensure_dir("output");

    /* ============================================================ */
    printf("==============================================================\n");
    printf("  Mini Compiler for Toy-C  →  MiniRISC Assembly\n");
    printf("  Source: %s\n", argv[1]);
    printf("==============================================================\n\n");

    /* ---- Phase 1: Lexical Analysis ---- */
    printf("=== Phase 1: Lexical Analysis ===\n");
    token_fp = open_output("output/tokens.txt");

    /* ---- Phase 2: Syntax Analysis ---- */
    /* (the parser drives the lexer, so both phases run together) */
    printf("\n=== Phase 2: Syntax Analysis (Parsing) ===\n");
    int parse_result = yyparse();
    fclose(src);
    if (token_fp) { fclose(token_fp); token_fp = NULL; }

    if (parse_result != 0 || !ast_root) {
        fprintf(stderr, "Parsing failed. Aborting.\n");
        return 1;
    }
    printf("  Parsing successful.\n");

    /* Print AST */
    printf("\n  --- Abstract Syntax Tree ---\n");
    print_ast(ast_root, 1, stdout);
    FILE *ast_fp = open_output("output/ast.txt");
    print_ast(ast_root, 0, ast_fp);
    fclose(ast_fp);
    printf("  [AST written to output/ast.txt]\n");

    /* ---- Phase 3: Semantic Analysis ---- */
    printf("\n=== Phase 3: Semantic Analysis ===\n");
    FILE *sem_fp = open_output("output/semantic.txt");
    int sem_errors = analyze_semantics(ast_root, sem_fp);
    fclose(sem_fp);
    printf("  [Semantic report written to output/semantic.txt]\n");

    if (sem_errors) {
        fprintf(stderr, "\nCompilation aborted due to semantic errors.\n");
        free_ast(ast_root);
        sym_free();
        return 1;
    }

    /* ---- Phase 4: Three Address Code Generation ---- */
    printf("\n=== Phase 4: Three Address Code Generation ===\n");
    TACInstr *tac = generate_tac(ast_root);
    printf("  --- TAC (unoptimized) ---\n");
    print_tac(tac, stdout);
    FILE *tac_fp = open_output("output/tac.txt");
    print_tac(tac, tac_fp);
    fclose(tac_fp);
    printf("  [TAC written to output/tac.txt]\n");

    /* ---- Phase 5: Optimization ---- */
    printf("\n=== Phase 5: Optimization ===\n");
    tac = optimize_tac(tac);
    printf("  --- TAC (optimized) ---\n");
    print_tac(tac, stdout);
    FILE *opt_fp = open_output("output/tac_optimized.txt");
    print_tac(tac, opt_fp);
    fclose(opt_fp);
    printf("  [Optimized TAC written to output/tac_optimized.txt]\n");

    /* ---- Phase 6: Target Code Generation ---- */
    printf("\n=== Phase 6: Target Code Generation (MiniRISC Assembly) ===\n");
    FILE *asm_fp = open_output("output/assembly.asm");
    generate_assembly(tac, asm_fp);
    fclose(asm_fp);
    printf("  [Assembly written to output/assembly.asm]\n");

    /* ---- Cleanup ---- */
    printf("\n==============================================================\n");
    printf("  Compilation complete. All outputs in output/ directory.\n");
    printf("==============================================================\n");

    free_tac(tac);
    free_ast(ast_root);
    sym_free();
    return 0;
}
