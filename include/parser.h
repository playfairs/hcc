#ifndef HCC_PARSER_H
#define HCC_PARSER_H

#include "arena.h"
#include "lexer.h"
#include "ast.h"

typedef struct {
    lexer_t lexer;
    token_t current;
    arena_t *arena;
} parser_t;

parser_t parser_create(const char *source, size_t source_len, arena_t *arena);
ast_decl_t *parser_parse(parser_t *parser);

#endif
