#ifndef HCC_SEMA_H
#define HCC_SEMA_H

#include "arena.h"
#include "ast.h"
#include "symbol.h"
#include "error.h"

typedef struct {
    symbol_table_t *symbols;
    arena_t *arena;
    uint32_t error_count;
} sema_context_t;

sema_context_t *sema_context_create(arena_t *arena);
void sema_context_destroy(sema_context_t *ctx);
int sema_check_decl(sema_context_t *ctx, ast_decl_t *decl);
int sema_check_module(sema_context_t *ctx, ast_decl_t **decls, uint32_t decl_count);

#endif
