#include "parser.h"
#include <stdlib.h>
#include <string.h>

static void parser_advance(parser_t *parser) {
    parser->current = lexer_next(&parser->lexer);
}

static int parser_check(parser_t *parser, token_kind_t kind) {
    return parser->current.kind == kind;
}

static int parser_match(parser_t *parser, token_kind_t kind) {
    if (parser_check(parser, kind)) {
        parser_advance(parser);
        return 1;
    }
    return 0;
}

static token_t parser_peek(parser_t *parser) {
    return parser->current;
}

static void parser_consume(parser_t *parser, token_kind_t kind) {
    if (!parser_check(parser, kind)) {
        return;
    }
    parser_advance(parser);
}

static ast_type_t parse_type(parser_t *parser) {
    ast_type_t type = {0};
    
    if (parser_check(parser, TOKEN_I8) || parser_check(parser, TOKEN_I16) ||
        parser_check(parser, TOKEN_I32) || parser_check(parser, TOKEN_I64) ||
        parser_check(parser, TOKEN_U8) || parser_check(parser, TOKEN_U16) ||
        parser_check(parser, TOKEN_U32) || parser_check(parser, TOKEN_U64) ||
        parser_check(parser, TOKEN_F32) || parser_check(parser, TOKEN_F64) ||
        parser_check(parser, TOKEN_U0)) {
        type.type_id = parser->current.kind;
        parser_advance(parser);
    }
    
    while (parser_match(parser, TOKEN_STAR)) {
        type.type_id = (type.type_id << 8) | 0xFF;
    }
    
    return type;
}

static ast_expr_t *parse_primary_expr(parser_t *parser);
static ast_expr_t *parse_postfix_expr(parser_t *parser);
static ast_expr_t *parse_unary_expr(parser_t *parser);
static ast_expr_t *parse_multiplicative_expr(parser_t *parser);
static ast_expr_t *parse_additive_expr(parser_t *parser);
static ast_expr_t *parse_shift_expr(parser_t *parser);
static ast_expr_t *parse_relational_expr(parser_t *parser);
static ast_expr_t *parse_equality_expr(parser_t *parser);
static ast_expr_t *parse_and_expr(parser_t *parser);
static ast_expr_t *parse_xor_expr(parser_t *parser);
static ast_expr_t *parse_or_expr(parser_t *parser);
static ast_expr_t *parse_logical_and_expr(parser_t *parser);
static ast_expr_t *parse_logical_or_expr(parser_t *parser);
static ast_expr_t *parse_assignment_expr(parser_t *parser);
static ast_expr_t *parse_expression(parser_t *parser);

static ast_expr_t *parse_primary_expr(parser_t *parser) {
    ast_expr_t *expr = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
    if (!expr) return NULL;
    
    expr->line = parser->current.line;
    expr->column = parser->current.column;
    
    if (parser_check(parser, TOKEN_NUMBER)) {
        expr->kind = AST_EXPR_NUMBER;
        expr->data.i64_value = parser->current.value.i64_value;
        parser_advance(parser);
        return expr;
    }
    
    if (parser_check(parser, TOKEN_STRING)) {
        expr->kind = AST_EXPR_STRING;
        size_t len = parser->current.text_len + 1;
        char *str = (char *)arena_alloc(parser->arena, len);
        if (str) {
            strncpy(str, parser->current.text, parser->current.text_len);
            str[parser->current.text_len] = '\0';
            expr->data.string_value = str;
        }
        parser_advance(parser);
        return expr;
    }
    
    if (parser_check(parser, TOKEN_IDENT)) {
        expr->kind = AST_EXPR_IDENT;
        size_t len = parser->current.text_len + 1;
        char *name = (char *)arena_alloc(parser->arena, len);
        if (name) {
            strncpy(name, parser->current.text, parser->current.text_len);
            name[parser->current.text_len] = '\0';
            expr->data.ident_name = name;
        }
        parser_advance(parser);
        return expr;
    }
    
    if (parser_match(parser, TOKEN_LPAREN)) {
        ast_expr_t *inner = parse_expression(parser);
        parser_consume(parser, TOKEN_RPAREN);
        return inner ? inner : expr;
    }
    
    return expr;
}

static ast_expr_t *parse_postfix_expr(parser_t *parser) {
    ast_expr_t *expr = parse_primary_expr(parser);
    if (!expr) return NULL;
    
    while (1) {
        if (parser_match(parser, TOKEN_LBRACKET)) {
            ast_expr_t *index_expr = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
            if (index_expr) {
                index_expr->kind = AST_EXPR_INDEX;
                index_expr->line = expr->line;
                index_expr->data.index_op.array = expr;
                index_expr->data.index_op.index = parse_expression(parser);
                parser_consume(parser, TOKEN_RBRACKET);
                expr = index_expr;
            }
        } else if (parser_match(parser, TOKEN_LPAREN)) {
            ast_expr_t *call_expr = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
            if (call_expr) {
                call_expr->kind = AST_EXPR_CALL;
                call_expr->line = expr->line;
                call_expr->data.call.func = expr;
                call_expr->data.call.args = NULL;
                call_expr->data.call.arg_count = 0;
                
                if (!parser_check(parser, TOKEN_RPAREN)) {
                    uint32_t arg_count = 1;
                    while (parser_match(parser, TOKEN_COMMA)) {
                        arg_count++;
                    }
                    ast_expr_t **args = (ast_expr_t **)arena_alloc(parser->arena, 
                                                                    arg_count * sizeof(ast_expr_t *));
                    if (args) {
                        args[0] = parse_assignment_expr(parser);
                        for (uint32_t i = 1; i < arg_count; i++) {
                            args[i] = parse_assignment_expr(parser);
                        }
                        call_expr->data.call.args = args;
                        call_expr->data.call.arg_count = arg_count;
                    }
                }
                parser_consume(parser, TOKEN_RPAREN);
                expr = call_expr;
            }
        } else if (parser_match(parser, TOKEN_DOT)) {
            if (parser_check(parser, TOKEN_IDENT)) {
                ast_expr_t *member_expr = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
                if (member_expr) {
                    member_expr->kind = AST_EXPR_MEMBER;
                    member_expr->line = parser->current.line;
                    member_expr->data.member.object = expr;
                    
                    size_t len = parser->current.text_len + 1;
                    char *name = (char *)arena_alloc(parser->arena, len);
                    if (name) {
                        strncpy(name, parser->current.text, parser->current.text_len);
                        name[parser->current.text_len] = '\0';
                        member_expr->data.member.member_name = name;
                    }
                    parser_advance(parser);
                    expr = member_expr;
                }
            }
        } else if (parser_match(parser, TOKEN_ARROW)) {
            if (parser_check(parser, TOKEN_IDENT)) {
                ast_expr_t *deref = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
                if (deref) {
                    deref->kind = AST_EXPR_UNARY;
                    deref->line = expr->line;
                    deref->data.unary.op = TOKEN_STAR;
                    deref->data.unary.operand = expr;
                    
                    ast_expr_t *member_expr = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
                    if (member_expr) {
                        member_expr->kind = AST_EXPR_MEMBER;
                        member_expr->line = parser->current.line;
                        member_expr->data.member.object = deref;
                        
                        size_t len = parser->current.text_len + 1;
                        char *name = (char *)arena_alloc(parser->arena, len);
                        if (name) {
                            strncpy(name, parser->current.text, parser->current.text_len);
                            name[parser->current.text_len] = '\0';
                            member_expr->data.member.member_name = name;
                        }
                        parser_advance(parser);
                        expr = member_expr;
                    }
                }
            }
        } else {
            break;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_unary_expr(parser_t *parser) {
    if (parser_match(parser, TOKEN_PLUS) || parser_match(parser, TOKEN_MINUS) ||
        parser_match(parser, TOKEN_TILDE) || parser_match(parser, TOKEN_AMP) ||
        parser_match(parser, TOKEN_STAR) || parser_match(parser, TOKEN_INC) ||
        parser_match(parser, TOKEN_DEC)) {
        
        token_kind_t op = parser->current.kind;
        ast_expr_t *expr = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (expr) {
            expr->kind = AST_EXPR_UNARY;
            expr->line = parser->current.line;
            expr->data.unary.op = op;
            expr->data.unary.operand = parse_unary_expr(parser);
        }
        return expr;
    }
    
    if (parser_match(parser, TOKEN_SIZEOF)) {
        ast_expr_t *expr = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (expr) {
            expr->kind = AST_EXPR_UNARY;
            expr->line = parser->current.line;
            expr->data.unary.op = TOKEN_SIZEOF;
            if (parser_match(parser, TOKEN_LPAREN)) {
                parse_type(parser);
                parser_consume(parser, TOKEN_RPAREN);
            } else {
                expr->data.unary.operand = parse_unary_expr(parser);
            }
        }
        return expr;
    }
    
    return parse_postfix_expr(parser);
}

static ast_expr_t *parse_multiplicative_expr(parser_t *parser) {
    ast_expr_t *expr = parse_unary_expr(parser);
    
    while (parser_check(parser, TOKEN_STAR) || parser_check(parser, TOKEN_SLASH) ||
           parser_check(parser, TOKEN_PERCENT)) {
        token_kind_t op = parser->current.kind;
        parser_advance(parser);
        
        ast_expr_t *binary = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (binary) {
            binary->kind = AST_EXPR_BINARY;
            binary->line = expr->line;
            binary->data.binary.op = op;
            binary->data.binary.left = expr;
            binary->data.binary.right = parse_unary_expr(parser);
            expr = binary;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_additive_expr(parser_t *parser) {
    ast_expr_t *expr = parse_multiplicative_expr(parser);
    
    while (parser_check(parser, TOKEN_PLUS) || parser_check(parser, TOKEN_MINUS)) {
        token_kind_t op = parser->current.kind;
        parser_advance(parser);
        
        ast_expr_t *binary = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (binary) {
            binary->kind = AST_EXPR_BINARY;
            binary->line = expr->line;
            binary->data.binary.op = op;
            binary->data.binary.left = expr;
            binary->data.binary.right = parse_multiplicative_expr(parser);
            expr = binary;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_shift_expr(parser_t *parser) {
    ast_expr_t *expr = parse_additive_expr(parser);
    
    while (parser_check(parser, TOKEN_LSHIFT) || parser_check(parser, TOKEN_RSHIFT)) {
        token_kind_t op = parser->current.kind;
        parser_advance(parser);
        
        ast_expr_t *binary = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (binary) {
            binary->kind = AST_EXPR_BINARY;
            binary->line = expr->line;
            binary->data.binary.op = op;
            binary->data.binary.left = expr;
            binary->data.binary.right = parse_additive_expr(parser);
            expr = binary;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_relational_expr(parser_t *parser) {
    ast_expr_t *expr = parse_shift_expr(parser);
    
    while (parser_check(parser, TOKEN_LT) || parser_check(parser, TOKEN_LE) ||
           parser_check(parser, TOKEN_GT) || parser_check(parser, TOKEN_GE)) {
        token_kind_t op = parser->current.kind;
        parser_advance(parser);
        
        ast_expr_t *binary = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (binary) {
            binary->kind = AST_EXPR_BINARY;
            binary->line = expr->line;
            binary->data.binary.op = op;
            binary->data.binary.left = expr;
            binary->data.binary.right = parse_shift_expr(parser);
            expr = binary;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_equality_expr(parser_t *parser) {
    ast_expr_t *expr = parse_relational_expr(parser);
    
    while (parser_check(parser, TOKEN_EQ) || parser_check(parser, TOKEN_NE)) {
        token_kind_t op = parser->current.kind;
        parser_advance(parser);
        
        ast_expr_t *binary = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (binary) {
            binary->kind = AST_EXPR_BINARY;
            binary->line = expr->line;
            binary->data.binary.op = op;
            binary->data.binary.left = expr;
            binary->data.binary.right = parse_relational_expr(parser);
            expr = binary;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_and_expr(parser_t *parser) {
    ast_expr_t *expr = parse_equality_expr(parser);
    
    while (parser_match(parser, TOKEN_AMP)) {
        ast_expr_t *binary = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (binary) {
            binary->kind = AST_EXPR_BINARY;
            binary->line = expr->line;
            binary->data.binary.op = TOKEN_AMP;
            binary->data.binary.left = expr;
            binary->data.binary.right = parse_equality_expr(parser);
            expr = binary;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_xor_expr(parser_t *parser) {
    ast_expr_t *expr = parse_and_expr(parser);
    
    while (parser_match(parser, TOKEN_CARET)) {
        ast_expr_t *binary = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (binary) {
            binary->kind = AST_EXPR_BINARY;
            binary->line = expr->line;
            binary->data.binary.op = TOKEN_CARET;
            binary->data.binary.left = expr;
            binary->data.binary.right = parse_and_expr(parser);
            expr = binary;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_or_expr(parser_t *parser) {
    ast_expr_t *expr = parse_xor_expr(parser);
    
    while (parser_match(parser, TOKEN_PIPE)) {
        ast_expr_t *binary = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (binary) {
            binary->kind = AST_EXPR_BINARY;
            binary->line = expr->line;
            binary->data.binary.op = TOKEN_PIPE;
            binary->data.binary.left = expr;
            binary->data.binary.right = parse_xor_expr(parser);
            expr = binary;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_logical_and_expr(parser_t *parser) {
    ast_expr_t *expr = parse_or_expr(parser);
    
    while (parser_match(parser, TOKEN_LAND)) {
        ast_expr_t *binary = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (binary) {
            binary->kind = AST_EXPR_BINARY;
            binary->line = expr->line;
            binary->data.binary.op = TOKEN_LAND;
            binary->data.binary.left = expr;
            binary->data.binary.right = parse_or_expr(parser);
            expr = binary;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_logical_or_expr(parser_t *parser) {
    ast_expr_t *expr = parse_logical_and_expr(parser);
    
    while (parser_match(parser, TOKEN_LOR)) {
        ast_expr_t *binary = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (binary) {
            binary->kind = AST_EXPR_BINARY;
            binary->line = expr->line;
            binary->data.binary.op = TOKEN_LOR;
            binary->data.binary.left = expr;
            binary->data.binary.right = parse_logical_and_expr(parser);
            expr = binary;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_assignment_expr(parser_t *parser) {
    ast_expr_t *expr = parse_logical_or_expr(parser);
    
    if (parser_check(parser, TOKEN_ASSIGN) || parser_check(parser, TOKEN_PLUS_ASSIGN) ||
        parser_check(parser, TOKEN_MINUS_ASSIGN) || parser_check(parser, TOKEN_STAR_ASSIGN) ||
        parser_check(parser, TOKEN_SLASH_ASSIGN) || parser_check(parser, TOKEN_PERCENT_ASSIGN) ||
        parser_check(parser, TOKEN_AMP_ASSIGN) || parser_check(parser, TOKEN_PIPE_ASSIGN) ||
        parser_check(parser, TOKEN_CARET_ASSIGN) || parser_check(parser, TOKEN_LSHIFT_ASSIGN) ||
        parser_check(parser, TOKEN_RSHIFT_ASSIGN)) {
        
        token_kind_t op = parser->current.kind;
        parser_advance(parser);
        
        ast_expr_t *binary = (ast_expr_t *)arena_alloc(parser->arena, sizeof(ast_expr_t));
        if (binary) {
            binary->kind = AST_EXPR_BINARY;
            binary->line = expr->line;
            binary->data.binary.op = op;
            binary->data.binary.left = expr;
            binary->data.binary.right = parse_assignment_expr(parser);
            expr = binary;
        }
    }
    
    return expr;
}

static ast_expr_t *parse_expression(parser_t *parser) {
    return parse_assignment_expr(parser);
}

static ast_stmt_t *parse_statement(parser_t *parser);

static ast_stmt_t *parse_block_statement(parser_t *parser) {
    parser_consume(parser, TOKEN_LBRACE);
    
    ast_stmt_t *block = (ast_stmt_t *)arena_alloc(parser->arena, sizeof(ast_stmt_t));
    if (!block) return NULL;
    
    block->kind = AST_STMT_BLOCK;
    block->line = parser->current.line;
    block->data.block.stmts = NULL;
    block->data.block.count = 0;
    
    uint32_t stmt_count = 0;
    while (!parser_check(parser, TOKEN_RBRACE) && !parser_check(parser, TOKEN_EOF)) {
        stmt_count++;
    }
    
    if (stmt_count > 0) {
        ast_stmt_t **stmts = (ast_stmt_t **)arena_alloc(parser->arena, 
                                                         stmt_count * sizeof(ast_stmt_t *));
        if (stmts) {
            uint32_t idx = 0;
            while (!parser_check(parser, TOKEN_RBRACE) && !parser_check(parser, TOKEN_EOF)) {
                ast_stmt_t *stmt = parse_statement(parser);
                if (stmt) {
                    stmts[idx++] = stmt;
                }
            }
            block->data.block.stmts = stmts;
            block->data.block.count = idx;
        }
    }
    
    parser_consume(parser, TOKEN_RBRACE);
    return block;
}

static ast_stmt_t *parse_statement(parser_t *parser) {
    ast_stmt_t *stmt = (ast_stmt_t *)arena_alloc(parser->arena, sizeof(ast_stmt_t));
    if (!stmt) return NULL;
    
    stmt->line = parser->current.line;
    
    if (parser_check(parser, TOKEN_LBRACE)) {
        return parse_block_statement(parser);
    }
    
    if (parser_match(parser, TOKEN_IF)) {
        stmt->kind = AST_STMT_IF;
        parser_consume(parser, TOKEN_LPAREN);
        stmt->data.if_stmt.condition = parse_expression(parser);
        parser_consume(parser, TOKEN_RPAREN);
        stmt->data.if_stmt.then_branch = parse_statement(parser);
        stmt->data.if_stmt.else_branch = NULL;
        if (parser_match(parser, TOKEN_ELSE)) {
            stmt->data.if_stmt.else_branch = parse_statement(parser);
        }
        return stmt;
    }
    
    if (parser_match(parser, TOKEN_WHILE)) {
        stmt->kind = AST_STMT_WHILE;
        parser_consume(parser, TOKEN_LPAREN);
        stmt->data.while_stmt.condition = parse_expression(parser);
        parser_consume(parser, TOKEN_RPAREN);
        stmt->data.while_stmt.body = parse_statement(parser);
        return stmt;
    }
    
    if (parser_match(parser, TOKEN_FOR)) {
        stmt->kind = AST_STMT_FOR;
        parser_consume(parser, TOKEN_LPAREN);
        stmt->data.for_stmt.init = NULL;
        if (!parser_check(parser, TOKEN_SEMICOLON)) {
            ast_stmt_t *init = (ast_stmt_t *)arena_alloc(parser->arena, sizeof(ast_stmt_t));
            if (init) {
                init->kind = AST_STMT_EXPR;
                init->data.expr_stmt.expr = parse_expression(parser);
            }
            stmt->data.for_stmt.init = init;
        }
        parser_consume(parser, TOKEN_SEMICOLON);
        stmt->data.for_stmt.condition = NULL;
        if (!parser_check(parser, TOKEN_SEMICOLON)) {
            stmt->data.for_stmt.condition = parse_expression(parser);
        }
        parser_consume(parser, TOKEN_SEMICOLON);
        stmt->data.for_stmt.update = NULL;
        if (!parser_check(parser, TOKEN_RPAREN)) {
            stmt->data.for_stmt.update = parse_expression(parser);
        }
        parser_consume(parser, TOKEN_RPAREN);
        stmt->data.for_stmt.body = parse_statement(parser);
        return stmt;
    }
    
    if (parser_match(parser, TOKEN_RETURN)) {
        stmt->kind = AST_STMT_RETURN;
        stmt->data.return_stmt.value = NULL;
        if (!parser_check(parser, TOKEN_SEMICOLON)) {
            stmt->data.return_stmt.value = parse_expression(parser);
        }
        parser_consume(parser, TOKEN_SEMICOLON);
        return stmt;
    }
    
    if (parser_match(parser, TOKEN_BREAK)) {
        stmt->kind = AST_STMT_BREAK;
        parser_consume(parser, TOKEN_SEMICOLON);
        return stmt;
    }
    
    if (parser_match(parser, TOKEN_CONTINUE)) {
        stmt->kind = AST_STMT_CONTINUE;
        parser_consume(parser, TOKEN_SEMICOLON);
        return stmt;
    }
    
    stmt->kind = AST_STMT_EXPR;
    stmt->data.expr_stmt.expr = parse_expression(parser);
    parser_consume(parser, TOKEN_SEMICOLON);
    return stmt;
}

static ast_decl_t *parse_declaration(parser_t *parser);

parser_t parser_create(const char *source, size_t source_len, arena_t *arena) {
    parser_t parser = {
        .lexer = lexer_create(source, source_len, arena),
        .arena = arena,
    };
    parser_advance(&parser);
    return parser;
}

ast_decl_t *parser_parse(parser_t *parser) {
    ast_decl_t *decl = parse_declaration(parser);
    return decl;
}

static ast_decl_t *parse_declaration(parser_t *parser) {
    if (parser_check(parser, TOKEN_STRUCT)) {
        parser_advance(parser);
        ast_decl_t *decl = (ast_decl_t *)arena_alloc(parser->arena, sizeof(ast_decl_t));
        if (!decl) return NULL;
        
        decl->kind = AST_DECL_STRUCT;
        decl->line = parser->current.line;
        
        if (parser_check(parser, TOKEN_IDENT)) {
            size_t len = parser->current.text_len + 1;
            char *name = (char *)arena_alloc(parser->arena, len);
            if (name) {
                strncpy(name, parser->current.text, parser->current.text_len);
                name[parser->current.text_len] = '\0';
                decl->name = name;
            }
            parser_advance(parser);
        }
        
        parser_consume(parser, TOKEN_LBRACE);
        decl->data.struct_decl.members = NULL;
        decl->data.struct_decl.member_count = 0;
        parser_consume(parser, TOKEN_RBRACE);
        parser_consume(parser, TOKEN_SEMICOLON);
        return decl;
    }
    
    if (parser_check(parser, TOKEN_ENUM)) {
        parser_advance(parser);
        ast_decl_t *decl = (ast_decl_t *)arena_alloc(parser->arena, sizeof(ast_decl_t));
        if (!decl) return NULL;
        
        decl->kind = AST_DECL_ENUM;
        decl->line = parser->current.line;
        
        if (parser_check(parser, TOKEN_IDENT)) {
            size_t len = parser->current.text_len + 1;
            char *name = (char *)arena_alloc(parser->arena, len);
            if (name) {
                strncpy(name, parser->current.text, parser->current.text_len);
                name[parser->current.text_len] = '\0';
                decl->name = name;
            }
            parser_advance(parser);
        }
        
        parser_consume(parser, TOKEN_LBRACE);
        decl->data.enum_decl.values = NULL;
        decl->data.enum_decl.value_count = 0;
        parser_consume(parser, TOKEN_RBRACE);
        parser_consume(parser, TOKEN_SEMICOLON);
        return decl;
    }
    
    ast_type_t type = parse_type(parser);
    
    if (!parser_check(parser, TOKEN_IDENT)) {
        return NULL;
    }
    
    size_t name_len = parser->current.text_len + 1;
    char *name = (char *)arena_alloc(parser->arena, name_len);
    if (!name) return NULL;
    strncpy(name, parser->current.text, parser->current.text_len);
    name[parser->current.text_len] = '\0';
    
    uint32_t line = parser->current.line;
    parser_advance(parser);
    
    if (parser_match(parser, TOKEN_LPAREN)) {
        ast_decl_t *decl = (ast_decl_t *)arena_alloc(parser->arena, sizeof(ast_decl_t));
        if (!decl) return NULL;
        
        decl->kind = AST_DECL_FUNC;
        decl->name = name;
        decl->line = line;
        decl->data.func.return_type = type;
        decl->data.func.params = NULL;
        decl->data.func.param_count = 0;
        
        if (!parser_check(parser, TOKEN_RPAREN)) {
            uint32_t param_count = 1;
            while (parser_match(parser, TOKEN_COMMA)) {
                param_count++;
            }
            ast_decl_t **params = (ast_decl_t **)arena_alloc(parser->arena, 
                                                              param_count * sizeof(ast_decl_t *));
            if (params) {
                for (uint32_t i = 0; i < param_count; i++) {
                    params[i] = NULL;
                }
                decl->data.func.params = params;
                decl->data.func.param_count = param_count;
            }
        }
        
        parser_consume(parser, TOKEN_RPAREN);
        
        if (parser_check(parser, TOKEN_LBRACE)) {
            decl->data.func.body = parse_block_statement(parser);
        } else {
            parser_consume(parser, TOKEN_SEMICOLON);
        }
        
        return decl;
    }
    
    ast_decl_t *decl = (ast_decl_t *)arena_alloc(parser->arena, sizeof(ast_decl_t));
    if (!decl) return NULL;
    
    decl->kind = AST_DECL_VAR;
    decl->name = name;
    decl->line = line;
    decl->data.var.type = type;
    decl->data.var.init = NULL;
    
    if (parser_match(parser, TOKEN_ASSIGN)) {
        decl->data.var.init = parse_expression(parser);
    }
    
    parser_consume(parser, TOKEN_SEMICOLON);
    return decl;
}
