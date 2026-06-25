#ifndef HCC_SYMBOL_H
#define HCC_SYMBOL_H

#include <stdint.h>
#include "arena.h"

typedef enum {
    SYM_VARIABLE,
    SYM_FUNCTION,
    SYM_STRUCT,
    SYM_ENUM,
    SYM_TYPE,
} symbol_kind_t;

typedef struct symbol {
    const char *name;
    symbol_kind_t kind;
    uint32_t type_id;
    uint32_t line;
    struct symbol *next;
} symbol_t;

typedef struct scope {
    symbol_t *symbols;
    struct scope *parent;
    arena_t *arena;
} scope_t;

typedef struct symbol_table {
    scope_t *current_scope;
    arena_t *arena;
} symbol_table_t;

symbol_table_t *symbol_table_create(arena_t *arena);
void symbol_table_destroy(symbol_table_t *table);
void symbol_table_push_scope(symbol_table_t *table);
void symbol_table_pop_scope(symbol_table_t *table);
symbol_t *symbol_table_lookup(symbol_table_t *table, const char *name);
symbol_t *symbol_table_lookup_local(symbol_table_t *table, const char *name);
symbol_t *symbol_table_declare(symbol_table_t *table, const char *name, 
                                symbol_kind_t kind, uint32_t type_id, uint32_t line);

#endif
