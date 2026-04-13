#ifndef SYMTAB_H
#define SYMTAB_H

#define SYMTAB_SIZE 211   /* prime for better hashing */

typedef struct SymbolEntry {
    char *name;
    char *type;            /* "int" for now */
    int declared_line;
    struct SymbolEntry *next;   /* chaining */
} SymbolEntry;

void          sym_init(void);
int           sym_insert(const char *name, const char *type, int line);  /* 0=ok, -1=dup */
SymbolEntry  *sym_lookup(const char *name);
void          sym_print(FILE *fp);
void          sym_free(void);

#endif
