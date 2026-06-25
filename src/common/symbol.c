#include "symbol.h"
#include <string.h>

symbol_table_t *symbol_table_create(arena_t *arena) {
    symbol_table_t *table = (symbol_table_t *)arena_alloc(arena, sizeof(symbol_table_t));
    if (!table) return NULL;
    
    scope_t *global = (scope_t *)arena_alloc(arena, sizeof(scope_t));
    if (!global) return NULL;
    
    global->symbols = NULL;
    global->parent = NULL;
    global->arena = arena;
    
    table->current_scope = global;
    table->arena = arena;
    
    return table;
}

void symbol_table_destroy(symbol_table_t *table) {
    (void)table;
}

void symbol_table_push_scope(symbol_table_t *table) {
    scope_t *new_scope = (scope_t *)arena_alloc(table->arena, sizeof(scope_t));
    if (!new_scope) return;
    
    new_scope->symbols = NULL;
    new_scope->parent = table->current_scope;
    new_scope->arena = table->arena;
    
    table->current_scope = new_scope;
}

void symbol_table_pop_scope(symbol_table_t *table) {
    if (table->current_scope->parent) {
        table->current_scope = table->current_scope->parent;
    }
}

symbol_t *symbol_table_lookup_local(symbol_table_t *table, const char *name) {
    symbol_t *sym = table->current_scope->symbols;
    while (sym) {
        if (strcmp(sym->name, name) == 0) {
            return sym;
        }
        sym = sym->next;
    }
    return NULL;
}

symbol_t *symbol_table_lookup(symbol_table_t *table, const char *name) {
    scope_t *scope = table->current_scope;
    while (scope) {
        symbol_t *sym = scope->symbols;
        while (sym) {
            if (strcmp(sym->name, name) == 0) {
                return sym;
            }
            sym = sym->next;
        }
        scope = scope->parent;
    }
    return NULL;
}

symbol_t *symbol_table_declare(symbol_table_t *table, const char *name,
                                symbol_kind_t kind, uint32_t type_id, uint32_t line) {
    symbol_t *existing = symbol_table_lookup_local(table, name);
    if (existing) {
        return NULL;
    }
    
    size_t name_len = strlen(name) + 1;
    char *sym_name = (char *)arena_alloc(table->arena, name_len);
    if (!sym_name) return NULL;
    strcpy(sym_name, name);
    
    symbol_t *sym = (symbol_t *)arena_alloc(table->arena, sizeof(symbol_t));
    if (!sym) return NULL;
    
    sym->name = sym_name;
    sym->kind = kind;
    sym->type_id = type_id;
    sym->line = line;
    sym->next = table->current_scope->symbols;
    
    table->current_scope->symbols = sym;
    return sym;
}
