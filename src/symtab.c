#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symtab.h"

static SymbolEntry *table[SYMTAB_SIZE];

static unsigned hash(const char *s) {
    unsigned h = 0;
    while (*s) h = h * 31 + (unsigned)*s++;
    return h % SYMTAB_SIZE;
}

void sym_init(void) {
    for (int i = 0; i < SYMTAB_SIZE; i++) table[i] = NULL;
}

int sym_insert(const char *name, const char *type, int line) {
    if (sym_lookup(name)) return -1;  /* duplicate */
    unsigned idx = hash(name);
    SymbolEntry *e = (SymbolEntry *)malloc(sizeof(SymbolEntry));
    if (!e) { fprintf(stderr, "Out of memory\n"); exit(1); }
    e->name = strdup(name);
    e->type = strdup(type);
    e->declared_line = line;
    e->next = table[idx];
    table[idx] = e;
    return 0;
}

SymbolEntry *sym_lookup(const char *name) {
    unsigned idx = hash(name);
    for (SymbolEntry *e = table[idx]; e; e = e->next)
        if (strcmp(e->name, name) == 0) return e;
    return NULL;
}

void sym_print(FILE *fp) {
    fprintf(fp, "%-15s %-10s %s\n", "Name", "Type", "Declared@Line");
    fprintf(fp, "--------------------------------------\n");
    for (int i = 0; i < SYMTAB_SIZE; i++)
        for (SymbolEntry *e = table[i]; e; e = e->next)
            fprintf(fp, "%-15s %-10s %d\n", e->name, e->type, e->declared_line);
}

void sym_free(void) {
    for (int i = 0; i < SYMTAB_SIZE; i++) {
        SymbolEntry *e = table[i];
        while (e) {
            SymbolEntry *tmp = e;
            e = e->next;
            free(tmp->name);
            free(tmp->type);
            free(tmp);
        }
        table[i] = NULL;
    }
}
