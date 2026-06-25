#ifndef HCC_LEXER_H
#define HCC_LEXER_H

#include <stdint.h>
#include "arena.h"

typedef enum {
    TOKEN_EOF,
    TOKEN_INVALID,
    
    TOKEN_IDENT,
    TOKEN_NUMBER,
    TOKEN_STRING,
    
    TOKEN_I8,
    TOKEN_I16,
    TOKEN_I32,
    TOKEN_I64,
    TOKEN_U8,
    TOKEN_U16,
    TOKEN_U32,
    TOKEN_U64,
    TOKEN_F32,
    TOKEN_F64,
    TOKEN_U0,
    
    TOKEN_IF,
    TOKEN_ELSE,
    TOKEN_WHILE,
    TOKEN_FOR,
    TOKEN_RETURN,
    TOKEN_BREAK,
    TOKEN_CONTINUE,
    TOKEN_SWITCH,
    TOKEN_CASE,
    TOKEN_DEFAULT,
    TOKEN_STRUCT,
    TOKEN_ENUM,
    TOKEN_EXTERN,
    TOKEN_STATIC,
    TOKEN_SIZEOF,
    
    TOKEN_LBRACE,
    TOKEN_RBRACE,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LBRACKET,
    TOKEN_RBRACKET,
    TOKEN_SEMICOLON,
    TOKEN_COMMA,
    TOKEN_DOT,
    TOKEN_ARROW,
    TOKEN_COLON,
    TOKEN_QUESTION,
    
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_STAR,
    TOKEN_SLASH,
    TOKEN_PERCENT,
    TOKEN_AMP,
    TOKEN_PIPE,
    TOKEN_CARET,
    TOKEN_TILDE,
    TOKEN_LSHIFT,
    TOKEN_RSHIFT,
    
    TOKEN_EQ,
    TOKEN_NE,
    TOKEN_LT,
    TOKEN_LE,
    TOKEN_GT,
    TOKEN_GE,
    TOKEN_LAND,
    TOKEN_LOR,
    
    TOKEN_ASSIGN,
    TOKEN_PLUS_ASSIGN,
    TOKEN_MINUS_ASSIGN,
    TOKEN_STAR_ASSIGN,
    TOKEN_SLASH_ASSIGN,
    TOKEN_PERCENT_ASSIGN,
    TOKEN_AMP_ASSIGN,
    TOKEN_PIPE_ASSIGN,
    TOKEN_CARET_ASSIGN,
    TOKEN_LSHIFT_ASSIGN,
    TOKEN_RSHIFT_ASSIGN,
    
    TOKEN_INC,
    TOKEN_DEC,
} token_kind_t;

typedef struct {
    token_kind_t kind;
    uint32_t line;
    uint32_t column;
    const char *text;
    size_t text_len;
    union {
        int64_t i64_value;
        uint64_t u64_value;
        double f64_value;
    } value;
} token_t;

typedef struct {
    const char *source;
    size_t source_len;
    size_t offset;
    uint32_t line;
    uint32_t column;
    arena_t *arena;
} lexer_t;

lexer_t lexer_create(const char *source, size_t source_len, arena_t *arena);
token_t lexer_next(lexer_t *lexer);

#endif
