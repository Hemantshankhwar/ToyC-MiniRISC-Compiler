#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include "tac.h"
#include "codegen.h"

/* ================================================================
   MiniRISC Code Generator
   Registers: R0 (always 0), R1–R7 (general purpose)
   ================================================================ */

#define NUM_REGS 7   /* R1 to R7 */

typedef struct {
    char *contents;   /* name of variable/temp currently in this reg, or NULL */
    int   last_used;  /* instruction counter for LRU eviction */
    int   dirty;      /* 1 if modified since last STORE */
} RegDescriptor;

static RegDescriptor regs[NUM_REGS + 1];  /* index 1..7 */
static int instr_counter = 0;
static FILE *out;

/* ---- helpers ---- */

static int is_number(const char *s) {
    if (!s) return 0;
    if (*s == '-') s++;
    if (*s == '\0') return 0;
    while (*s) { if (!isdigit((unsigned char)*s)) return 0; s++; }
    return 1;
}

static int is_temp(const char *s) {
    return s && s[0] == 't' && isdigit((unsigned char)s[1]);
}

static void emit_asm(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vfprintf(out, fmt, args);
    fprintf(out, "\n");
    va_end(args);

    /* also print to stdout */
    va_start(args, fmt);
    printf("  ");
    vprintf(fmt, args);
    printf("\n");
    va_end(args);
}

static void init_regs(void) {
    for (int i = 1; i <= NUM_REGS; i++) {
        regs[i].contents = NULL;
        regs[i].last_used = 0;
        regs[i].dirty = 0;
    }
    instr_counter = 0;
}

/* Find register holding 'name'. Returns reg number or 0. */
static int find_reg(const char *name) {
    for (int i = 1; i <= NUM_REGS; i++)
        if (regs[i].contents && strcmp(regs[i].contents, name) == 0)
            return i;
    return 0;
}

/* Find a free register. Returns reg number or 0. */
static int find_free_reg(void) {
    for (int i = 1; i <= NUM_REGS; i++)
        if (!regs[i].contents) return i;
    return 0;
}

/* Spill the LRU register. Returns the freed reg. */
static int spill_lru(void) {
    int min_time = instr_counter + 1;
    int victim = 1;
    for (int i = 1; i <= NUM_REGS; i++) {
        if (regs[i].last_used < min_time) {
            min_time = regs[i].last_used;
            victim = i;
        }
    }
    /* write back if dirty and it's a real variable (not a temp or number literal) */
    if (regs[victim].dirty && regs[victim].contents &&
        !is_temp(regs[victim].contents) && !is_number(regs[victim].contents)) {
        emit_asm("STORE R%d, %s", victim, regs[victim].contents);
    }
    free(regs[victim].contents);
    regs[victim].contents = NULL;
    regs[victim].dirty = 0;
    return victim;
}

/* Allocate a register for 'name'. Loads from memory if needed. */
static int alloc_reg(const char *name) {
    instr_counter++;
    int r = find_reg(name);
    if (r) { regs[r].last_used = instr_counter; return r; }

    r = find_free_reg();
    if (!r) r = spill_lru();

    regs[r].contents = strdup(name);
    regs[r].last_used = instr_counter;
    regs[r].dirty = 0;

    /* load value */
    if (is_number(name)) {
        emit_asm("LI R%d, %s", r, name);
    } else {
        emit_asm("LOAD R%d, %s", r, name);
    }
    return r;
}

/* Allocate a register for the result (don't load — we're about to write it). */
static int alloc_result_reg(const char *name) {
    instr_counter++;
    /* if already in a register, reuse it */
    int r = find_reg(name);
    if (r) { regs[r].last_used = instr_counter; regs[r].dirty = 1; return r; }

    r = find_free_reg();
    if (!r) r = spill_lru();

    regs[r].contents = strdup(name);
    regs[r].last_used = instr_counter;
    regs[r].dirty = 1;
    return r;
}

/* Free (release) register holding 'name' if it's a temp */
static void release_if_temp(const char *name) {
    if (!is_temp(name)) return;
    int r = find_reg(name);
    if (r) {
        free(regs[r].contents);
        regs[r].contents = NULL;
        regs[r].dirty = 0;
    }
}

/* Store all dirty non-temp, non-number registers back to memory */
static void flush_all(void) {
    for (int i = 1; i <= NUM_REGS; i++) {
        if (regs[i].dirty && regs[i].contents &&
            !is_temp(regs[i].contents) && !is_number(regs[i].contents)) {
            emit_asm("STORE R%d, %s", i, regs[i].contents);
            regs[i].dirty = 0;
        }
    }
}

/* Map TAC op to asm mnemonic */
static const char *op_to_mnemonic(const char *op) {
    if (strcmp(op, "+") == 0)  return "ADD";
    if (strcmp(op, "-") == 0)  return "SUB";
    if (strcmp(op, "*") == 0)  return "MUL";
    if (strcmp(op, "/") == 0)  return "DIV";
    if (strcmp(op, "<") == 0)  return "SLT";
    if (strcmp(op, ">") == 0)  return "SGT";
    if (strcmp(op, "==") == 0) return "SEQ";
    if (strcmp(op, "!=") == 0) return "SNE";
    return "???";
}

/* ================================================================ */
void generate_assembly(TACInstr *head, FILE *fp) {
    out = fp;
    init_regs();

    emit_asm("; --- MiniRISC Assembly ---");

    for (TACInstr *i = head; i; i = i->next) {
        if (!i->op) continue;

        /* ---- label ---- */
        if (strcmp(i->op, "label") == 0) {
            /* flush dirty regs before a label (could be a branch target) */
            flush_all();
            emit_asm("%s:", i->result);
            continue;
        }

        /* ---- goto ---- */
        if (strcmp(i->op, "goto") == 0) {
            flush_all();
            emit_asm("J %s", i->result);
            continue;
        }

        /* ---- if_false ---- */
        if (strcmp(i->op, "if_false") == 0) {
            int rc = alloc_reg(i->arg1);
            flush_all();
            emit_asm("BEQ R%d, R0, %s", rc, i->result);
            release_if_temp(i->arg1);
            continue;
        }

        /* ---- simple assignment: result = arg1 ---- */
        if (strcmp(i->op, "=") == 0 && !i->arg2) {
            if (is_number(i->arg1)) {
                int rd = alloc_result_reg(i->result);
                emit_asm("LI R%d, %s", rd, i->arg1);
            } else {
                int rs = alloc_reg(i->arg1);
                /* if result is same value, just alias the register */
                int rd = alloc_result_reg(i->result);
                if (rd != rs)
                    emit_asm("ADD R%d, R%d, R0", rd, rs);   /* MOV via ADD */
                release_if_temp(i->arg1);
            }
            /* if result is a real variable, we need to store eventually */
            if (!is_temp(i->result)) {
                int rd = find_reg(i->result);
                if (rd) {
                    emit_asm("STORE R%d, %s", rd, i->result);
                    regs[rd].dirty = 0;
                }
            }
            continue;
        }

        /* ---- binary operation: result = arg1 op arg2 ---- */
        if (i->arg1 && i->arg2) {
            int r1, r2;
            if (is_number(i->arg1)) {
                r1 = alloc_result_reg(i->arg1);
                emit_asm("LI R%d, %s", r1, i->arg1);
            } else {
                r1 = alloc_reg(i->arg1);
            }
            if (is_number(i->arg2)) {
                r2 = alloc_result_reg(i->arg2);
                emit_asm("LI R%d, %s", r2, i->arg2);
            } else {
                r2 = alloc_reg(i->arg2);
            }
            int rd = alloc_result_reg(i->result);
            emit_asm("%s R%d, R%d, R%d", op_to_mnemonic(i->op), rd, r1, r2);

            release_if_temp(i->arg1);
            release_if_temp(i->arg2);

            /* store back if real variable */
            if (!is_temp(i->result)) {
                emit_asm("STORE R%d, %s", rd, i->result);
                regs[rd].dirty = 0;
            }
            continue;
        }
    }

    /* flush remaining dirty registers */
    flush_all();
    emit_asm("HALT");
}
