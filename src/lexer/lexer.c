#include "lexer.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *text;
    token_kind_t kind;
} keyword_entry_t;

static const keyword_entry_t keywords[] = {
    {"I8",       TOKEN_I8},
    {"I16",      TOKEN_I16},
    {"I32",      TOKEN_I32},
    {"I64",      TOKEN_I64},
    {"U8",       TOKEN_U8},
    {"U16",      TOKEN_U16},
    {"U32",      TOKEN_U32},
    {"U64",      TOKEN_U64},
    {"F32",      TOKEN_F32},
    {"F64",      TOKEN_F64},
    {"U0",       TOKEN_U0},
    {"if",       TOKEN_IF},
    {"else",     TOKEN_ELSE},
    {"while",    TOKEN_WHILE},
    {"for",      TOKEN_FOR},
    {"return",   TOKEN_RETURN},
    {"break",    TOKEN_BREAK},
    {"continue", TOKEN_CONTINUE},
    {"switch",   TOKEN_SWITCH},
    {"case",     TOKEN_CASE},
    {"default",  TOKEN_DEFAULT},
    {"struct",   TOKEN_STRUCT},
    {"enum",     TOKEN_ENUM},
    {"extern",   TOKEN_EXTERN},
    {"static",   TOKEN_STATIC},
    {"sizeof",   TOKEN_SIZEOF},
};

static const size_t keyword_count = sizeof(keywords) / sizeof(keywords[0]);

static token_kind_t lookup_keyword(const char *text, size_t len) {
    for (size_t i = 0; i < keyword_count; i++) {
        if (strlen(keywords[i].text) == len && 
            strncmp(keywords[i].text, text, len) == 0) {
            return keywords[i].kind;
        }
    }
    return TOKEN_IDENT;
}

static void skip_whitespace(lexer_t *lexer) {
    while (lexer->offset < lexer->source_len) {
        char c = lexer->source[lexer->offset];
        if (c == ' ' || c == '\t' || c == '\r') {
            lexer->offset++;
            lexer->column++;
        } else if (c == '\n') {
            lexer->offset++;
            lexer->line++;
            lexer->column = 1;
        } else {
            break;
        }
    }
}

static void skip_line_comment(lexer_t *lexer) {
    if (lexer->offset + 1 < lexer->source_len &&
        lexer->source[lexer->offset] == '/' &&
        lexer->source[lexer->offset + 1] == '/') {
        lexer->offset += 2;
        lexer->column += 2;
        while (lexer->offset < lexer->source_len && 
               lexer->source[lexer->offset] != '\n') {
            lexer->offset++;
            lexer->column++;
        }
    }
}

static void skip_block_comment(lexer_t *lexer) {
    if (lexer->offset + 1 < lexer->source_len &&
        lexer->source[lexer->offset] == '/' &&
        lexer->source[lexer->offset + 1] == '*') {
        lexer->offset += 2;
        lexer->column += 2;
        while (lexer->offset + 1 < lexer->source_len) {
            if (lexer->source[lexer->offset] == '\n') {
                lexer->line++;
                lexer->column = 1;
            } else if (lexer->source[lexer->offset] == '*' &&
                       lexer->source[lexer->offset + 1] == '/') {
                lexer->offset += 2;
                lexer->column += 2;
                return;
            } else {
                lexer->column++;
            }
            lexer->offset++;
        }
    }
}

static int64_t parse_integer(const char *text, size_t len) {
    int64_t value = 0;
    for (size_t i = 0; i < len; i++) {
        value = value * 10 + (text[i] - '0');
    }
    return value;
}

static double parse_float(const char *text, size_t len) {
    (void)len;
    return strtod(text, NULL);
}

static token_t make_token(token_kind_t kind, uint32_t line, uint32_t column,
                          const char *text, size_t text_len) {
    return (token_t){
        .kind = kind,
        .line = line,
        .column = column,
        .text = text,
        .text_len = text_len,
    };
}

lexer_t lexer_create(const char *source, size_t source_len, arena_t *arena) {
    return (lexer_t){
        .source = source,
        .source_len = source_len,
        .offset = 0,
        .line = 1,
        .column = 1,
        .arena = arena,
    };
}

token_t lexer_next(lexer_t *lexer) {
    while (1) {
        skip_whitespace(lexer);
        
        if (lexer->offset >= lexer->source_len) {
            return make_token(TOKEN_EOF, lexer->line, lexer->column, "", 0);
        }
        
        if (lexer->source[lexer->offset] == '/' && 
            lexer->offset + 1 < lexer->source_len) {
            if (lexer->source[lexer->offset + 1] == '/') {
                skip_line_comment(lexer);
                continue;
            } else if (lexer->source[lexer->offset + 1] == '*') {
                skip_block_comment(lexer);
                continue;
            }
        }
        break;
    }

    uint32_t token_line = lexer->line;
    uint32_t token_column = lexer->column;
    char c = lexer->source[lexer->offset];

    if (isalpha(c) || c == '_') {
        size_t start = lexer->offset;
        while (lexer->offset < lexer->source_len &&
               (isalnum(lexer->source[lexer->offset]) || 
                lexer->source[lexer->offset] == '_')) {
            lexer->offset++;
            lexer->column++;
        }
        size_t len = lexer->offset - start;
        token_kind_t kind = lookup_keyword(lexer->source + start, len);
        return make_token(kind, token_line, token_column,
                         lexer->source + start, len);
    }

    if (isdigit(c)) {
        size_t start = lexer->offset;
        int is_float = 0;
        while (lexer->offset < lexer->source_len) {
            char ch = lexer->source[lexer->offset];
            if (isdigit(ch)) {
                lexer->offset++;
                lexer->column++;
            } else if (ch == '.' && !is_float && 
                       lexer->offset + 1 < lexer->source_len &&
                       isdigit(lexer->source[lexer->offset + 1])) {
                is_float = 1;
                lexer->offset++;
                lexer->column++;
            } else {
                break;
            }
        }
        size_t len = lexer->offset - start;
        token_t token = make_token(TOKEN_NUMBER, token_line, token_column,
                                   lexer->source + start, len);
        if (is_float) {
            token.value.f64_value = parse_float(lexer->source + start, len);
        } else {
            token.value.i64_value = parse_integer(lexer->source + start, len);
        }
        return token;
    }

    if (c == '"') {
        size_t start = lexer->offset;
        lexer->offset++;
        lexer->column++;
        while (lexer->offset < lexer->source_len) {
            char ch = lexer->source[lexer->offset];
            if (ch == '"') {
                lexer->offset++;
                lexer->column++;
                break;
            } else if (ch == '\\' && lexer->offset + 1 < lexer->source_len) {
                lexer->offset += 2;
                lexer->column += 2;
            } else if (ch == '\n') {
                lexer->line++;
                lexer->column = 1;
                lexer->offset++;
            } else {
                lexer->offset++;
                lexer->column++;
            }
        }
        return make_token(TOKEN_STRING, token_line, token_column,
                         lexer->source + start + 1, 
                         lexer->offset - start - 2);
    }

    lexer->offset++;
    lexer->column++;

    switch (c) {
        case '{': return make_token(TOKEN_LBRACE, token_line, token_column, "{", 1);
        case '}': return make_token(TOKEN_RBRACE, token_line, token_column, "}", 1);
        case '(': return make_token(TOKEN_LPAREN, token_line, token_column, "(", 1);
        case ')': return make_token(TOKEN_RPAREN, token_line, token_column, ")", 1);
        case '[': return make_token(TOKEN_LBRACKET, token_line, token_column, "[", 1);
        case ']': return make_token(TOKEN_RBRACKET, token_line, token_column, "]", 1);
        case ';': return make_token(TOKEN_SEMICOLON, token_line, token_column, ";", 1);
        case ',': return make_token(TOKEN_COMMA, token_line, token_column, ",", 1);
        case '.': return make_token(TOKEN_DOT, token_line, token_column, ".", 1);
        case ':': return make_token(TOKEN_COLON, token_line, token_column, ":", 1);
        case '?': return make_token(TOKEN_QUESTION, token_line, token_column, "?", 1);
        case '~': return make_token(TOKEN_TILDE, token_line, token_column, "~", 1);
        case '+': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '+') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_INC, token_line, token_column, "++", 2);
            }
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_PLUS_ASSIGN, token_line, token_column, "+=", 2);
            }
            return make_token(TOKEN_PLUS, token_line, token_column, "+", 1);
        }
        case '-': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '-') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_DEC, token_line, token_column, "--", 2);
            }
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_MINUS_ASSIGN, token_line, token_column, "-=", 2);
            }
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '>') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_ARROW, token_line, token_column, "->", 2);
            }
            return make_token(TOKEN_MINUS, token_line, token_column, "-", 1);
        }
        case '*': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_STAR_ASSIGN, token_line, token_column, "*=", 2);
            }
            return make_token(TOKEN_STAR, token_line, token_column, "*", 1);
        }
        case '/': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_SLASH_ASSIGN, token_line, token_column, "/=", 2);
            }
            return make_token(TOKEN_SLASH, token_line, token_column, "/", 1);
        }
        case '%': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_PERCENT_ASSIGN, token_line, token_column, "%=", 2);
            }
            return make_token(TOKEN_PERCENT, token_line, token_column, "%", 1);
        }
        case '&': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '&') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_LAND, token_line, token_column, "&&", 2);
            }
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_AMP_ASSIGN, token_line, token_column, "&=", 2);
            }
            return make_token(TOKEN_AMP, token_line, token_column, "&", 1);
        }
        case '|': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '|') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_LOR, token_line, token_column, "||", 2);
            }
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_PIPE_ASSIGN, token_line, token_column, "|=", 2);
            }
            return make_token(TOKEN_PIPE, token_line, token_column, "|", 1);
        }
        case '^': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_CARET_ASSIGN, token_line, token_column, "^=", 2);
            }
            return make_token(TOKEN_CARET, token_line, token_column, "^", 1);
        }
        case '<': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '<') {
                lexer->offset++;
                lexer->column++;
                if (lexer->offset < lexer->source_len &&
                    lexer->source[lexer->offset] == '=') {
                    lexer->offset++;
                    lexer->column++;
                    return make_token(TOKEN_LSHIFT_ASSIGN, token_line, token_column, "<<=", 3);
                }
                return make_token(TOKEN_LSHIFT, token_line, token_column, "<<", 2);
            }
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_LE, token_line, token_column, "<=", 2);
            }
            return make_token(TOKEN_LT, token_line, token_column, "<", 1);
        }
        case '>': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '>') {
                lexer->offset++;
                lexer->column++;
                if (lexer->offset < lexer->source_len &&
                    lexer->source[lexer->offset] == '=') {
                    lexer->offset++;
                    lexer->column++;
                    return make_token(TOKEN_RSHIFT_ASSIGN, token_line, token_column, ">>=", 3);
                }
                return make_token(TOKEN_RSHIFT, token_line, token_column, ">>", 2);
            }
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_GE, token_line, token_column, ">=", 2);
            }
            return make_token(TOKEN_GT, token_line, token_column, ">", 1);
        }
        case '=': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_EQ, token_line, token_column, "==", 2);
            }
            return make_token(TOKEN_ASSIGN, token_line, token_column, "=", 1);
        }
        case '!': {
            if (lexer->offset < lexer->source_len &&
                lexer->source[lexer->offset] == '=') {
                lexer->offset++;
                lexer->column++;
                return make_token(TOKEN_NE, token_line, token_column, "!=", 2);
            }
            return make_token(TOKEN_INVALID, token_line, token_column, "!", 1);
        }
        default:
            return make_token(TOKEN_INVALID, token_line, token_column, "", 0);
    }
}
