#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "tac.h"
#include "optimizer.h"

/* ======== utility ======== */

static int is_number(const char *s) {
    if (!s) return 0;
    if (*s == '-') s++;  /* allow negative */
    if (*s == '\0') return 0;
    while (*s) { if (!isdigit((unsigned char)*s)) return 0; s++; }
    return 1;
}

static int is_temp(const char *s) {
    return s && s[0] == 't' && isdigit((unsigned char)s[1]);
}

static int is_arith_op(const char *op) {
    return op && (strcmp(op, "+") == 0 || strcmp(op, "-") == 0 ||
                  strcmp(op, "*") == 0 || strcmp(op, "/") == 0);
}

static int is_rel_op(const char *op) {
    return op && (strcmp(op, "<") == 0 || strcmp(op, ">") == 0 ||
                  strcmp(op, "==") == 0 || strcmp(op, "!=") == 0);
}

static int is_binop(const char *op) {
    return is_arith_op(op) || is_rel_op(op);
}

static int eval_op(const char *op, int a, int b) {
    if (strcmp(op, "+") == 0)  return a + b;
    if (strcmp(op, "-") == 0)  return a - b;
    if (strcmp(op, "*") == 0)  return a * b;
    if (strcmp(op, "/") == 0)  return b != 0 ? a / b : 0;
    if (strcmp(op, "<") == 0)  return a < b  ? 1 : 0;
    if (strcmp(op, ">") == 0)  return a > b  ? 1 : 0;
    if (strcmp(op, "==") == 0) return a == b ? 1 : 0;
    if (strcmp(op, "!=") == 0) return a != b ? 1 : 0;
    return 0;
}

/* ======== Pass 1: Constant Folding ======== */
/*   t1 = 3 + 5  -->  t1 = 8                  */
static int constant_folding(TACInstr *head) {
    int changed = 0;
    for (TACInstr *i = head; i; i = i->next) {
        if (is_binop(i->op) && is_number(i->arg1) && is_number(i->arg2)) {
            int result = eval_op(i->op, atoi(i->arg1), atoi(i->arg2));
            char buf[32];
            snprintf(buf, sizeof(buf), "%d", result);
            free(i->op);   i->op   = strdup("=");
            free(i->arg1); i->arg1 = strdup(buf);
            free(i->arg2); i->arg2 = NULL;
            changed = 1;
        }
    }
    return changed;
}

/* ======== Pass 2: Constant Propagation ======== */
/*   t1 = 5        (const assignment)              */
/*   t2 = t1 + x   -->  t2 = 5 + x                */
static int constant_propagation(TACInstr *head) {
    int changed = 0;
    for (TACInstr *i = head; i; i = i->next) {
        /* Look for  temp = const  (simple assignment) */
        if (i->op && strcmp(i->op, "=") == 0 && is_temp(i->result) && is_number(i->arg1)) {
            const char *temp_name = i->result;
            const char *const_val = i->arg1;
            /* propagate forward until temp is redefined */
            for (TACInstr *j = i->next; j; j = j->next) {
                /* stop if temp is redefined */
                if (j->result && strcmp(j->result, temp_name) == 0)
                    break;
                /* stop at labels/gotos (conservative) */
                if (j->op && (strcmp(j->op, "label") == 0 || strcmp(j->op, "goto") == 0))
                    break;
                /* replace uses in arg1 */
                if (j->arg1 && strcmp(j->arg1, temp_name) == 0) {
                    free(j->arg1);
                    j->arg1 = strdup(const_val);
                    changed = 1;
                }
                /* replace uses in arg2 */
                if (j->arg2 && strcmp(j->arg2, temp_name) == 0) {
                    free(j->arg2);
                    j->arg2 = strdup(const_val);
                    changed = 1;
                }
            }
        }
    }
    return changed;
}

/* ======== Pass 3: Common Sub-Expression Elimination ======== */
/*   t1 = a + b                                                 */
/*   ...  (a, b not redefined)                                  */
/*   t3 = a + b   -->  t3 = t1                                  */
static int cse(TACInstr *head) {
    int changed = 0;
    for (TACInstr *i = head; i; i = i->next) {
        if (!is_binop(i->op)) continue;
        /* search forward for identical expression */
        for (TACInstr *j = i->next; j; j = j->next) {
            /* if arg1 or arg2 of i is redefined, stop */
            if (j->result && i->arg1 && strcmp(j->result, i->arg1) == 0) break;
            if (j->result && i->arg2 && strcmp(j->result, i->arg2) == 0) break;
            /* stop at labels/gotos */
            if (j->op && (strcmp(j->op, "label") == 0 || strcmp(j->op, "goto") == 0)) break;

            if (is_binop(j->op) &&
                strcmp(i->op, j->op) == 0 &&
                i->arg1 && j->arg1 && strcmp(i->arg1, j->arg1) == 0 &&
                i->arg2 && j->arg2 && strcmp(i->arg2, j->arg2) == 0) {
                /* replace j with a copy of i's result */
                free(j->op);   j->op   = strdup("=");
                free(j->arg1); j->arg1 = strdup(i->result);
                free(j->arg2); j->arg2 = NULL;
                changed = 1;
            }
        }
    }
    return changed;
}

/* ======== Pass 4: Dead Code Elimination ======== */
/* Remove assignments to temps that are never read  */
static int is_used(TACInstr *start, const char *name) {
    for (TACInstr *i = start; i; i = i->next) {
        if (i->arg1 && strcmp(i->arg1, name) == 0) return 1;
        if (i->arg2 && strcmp(i->arg2, name) == 0) return 1;
        /* also check if_false uses arg1 */
    }
    return 0;
}

static TACInstr *dead_code_elimination(TACInstr *head, int *changed) {
    TACInstr dummy;
    dummy.next = head;
    TACInstr *prev = &dummy;

    for (TACInstr *i = head; i; ) {
        /* Only eliminate dead temp assignments, not labels/gotos/if_false */
        int can_eliminate = 0;
        if (i->op && strcmp(i->op, "=") == 0 && is_temp(i->result)) {
            if (!is_used(i->next, i->result))
                can_eliminate = 1;
        }
        if (is_binop(i->op) && is_temp(i->result)) {
            if (!is_used(i->next, i->result))
                can_eliminate = 1;
        }

        if (can_eliminate) {
            prev->next = i->next;
            TACInstr *tmp = i;
            i = i->next;
            free(tmp->op); free(tmp->arg1); free(tmp->arg2); free(tmp->result);
            free(tmp);
            *changed = 1;
        } else {
            prev = i;
            i = i->next;
        }
    }
    return dummy.next;
}

/* ======== Main optimizer loop ======== */
TACInstr *optimize_tac(TACInstr *head) {
    int changed;
    int pass = 0;
    do {
        changed = 0;
        changed |= constant_folding(head);
        changed |= constant_propagation(head);
        changed |= cse(head);
        head = dead_code_elimination(head, &changed);
        pass++;
    } while (changed && pass < 20);  /* safety limit */
    return head;
}
