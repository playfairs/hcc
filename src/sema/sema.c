#include "sema.h"
#include "lexer.h"
#include <stdlib.h>
#include <string.h>

static uint32_t type_id_from_token(token_kind_t kind) {
    switch (kind) {
        case TOKEN_I8:  return 1;
        case TOKEN_I16: return 2;
        case TOKEN_I32: return 3;
        case TOKEN_I64: return 4;
        case TOKEN_U8:  return 5;
        case TOKEN_U16: return 6;
        case TOKEN_U32: return 7;
        case TOKEN_U64: return 8;
        case TOKEN_F32: return 9;
        case TOKEN_F64: return 10;
        case TOKEN_U0:  return 11;
        default:        return 0;
    }
}

static int sema_check_expr(sema_context_t *ctx, ast_expr_t *expr);
static int sema_check_stmt(sema_context_t *ctx, ast_stmt_t *stmt);

static int sema_check_expr(sema_context_t *ctx, ast_expr_t *expr) {
    if (!expr) return 1;
    
    switch (expr->kind) {
        case AST_EXPR_NUMBER:
        case AST_EXPR_STRING:
            return 1;
            
        case AST_EXPR_IDENT: {
            symbol_t *sym = symbol_table_lookup(ctx->symbols, expr->data.ident_name);
            if (!sym) {
                error_t err = {
                    .filename = "unknown",
                    .line = expr->line,
                    .column = expr->column,
                    .kind = ERROR_UNDECLARED,
                    .message = "undefined identifier",
                };
                error_report(&err);
                ctx->error_count++;
                return 0;
            }
            return 1;
        }
        
        case AST_EXPR_BINARY: {
            int left_ok = sema_check_expr(ctx, expr->data.binary.left);
            int right_ok = sema_check_expr(ctx, expr->data.binary.right);
            return left_ok && right_ok;
        }
        
        case AST_EXPR_UNARY: {
            return sema_check_expr(ctx, expr->data.unary.operand);
        }
        
        case AST_EXPR_CALL: {
            symbol_t *func = symbol_table_lookup(ctx->symbols, 
                                                  expr->data.call.func->data.ident_name);
            if (!func || func->kind != SYM_FUNCTION) {
                error_t err = {
                    .filename = "unknown",
                    .line = expr->line,
                    .column = expr->column,
                    .kind = ERROR_UNDECLARED,
                    .message = "undefined function",
                };
                error_report(&err);
                ctx->error_count++;
                return 0;
            }
            
            int args_ok = 1;
            for (uint32_t i = 0; i < expr->data.call.arg_count; i++) {
                if (!sema_check_expr(ctx, expr->data.call.args[i])) {
                    args_ok = 0;
                }
            }
            return args_ok;
        }
        
        case AST_EXPR_INDEX: {
            int array_ok = sema_check_expr(ctx, expr->data.index_op.array);
            int index_ok = sema_check_expr(ctx, expr->data.index_op.index);
            return array_ok && index_ok;
        }
        
        case AST_EXPR_MEMBER: {
            return sema_check_expr(ctx, expr->data.member.object);
        }
        
        default:
            return 0;
    }
}

static int sema_check_stmt(sema_context_t *ctx, ast_stmt_t *stmt) {
    if (!stmt) return 1;
    
    switch (stmt->kind) {
        case AST_STMT_BLOCK: {
            symbol_table_push_scope(ctx->symbols);
            int ok = 1;
            for (uint32_t i = 0; i < stmt->data.block.count; i++) {
                if (!sema_check_stmt(ctx, stmt->data.block.stmts[i])) {
                    ok = 0;
                }
            }
            symbol_table_pop_scope(ctx->symbols);
            return ok;
        }
        
        case AST_STMT_EXPR: {
            return sema_check_expr(ctx, stmt->data.expr_stmt.expr);
        }
        
        case AST_STMT_IF: {
            int cond_ok = sema_check_expr(ctx, stmt->data.if_stmt.condition);
            int then_ok = sema_check_stmt(ctx, stmt->data.if_stmt.then_branch);
            int else_ok = 1;
            if (stmt->data.if_stmt.else_branch) {
                else_ok = sema_check_stmt(ctx, stmt->data.if_stmt.else_branch);
            }
            return cond_ok && then_ok && else_ok;
        }
        
        case AST_STMT_WHILE: {
            int cond_ok = sema_check_expr(ctx, stmt->data.while_stmt.condition);
            int body_ok = sema_check_stmt(ctx, stmt->data.while_stmt.body);
            return cond_ok && body_ok;
        }
        
        case AST_STMT_FOR: {
            symbol_table_push_scope(ctx->symbols);
            
            int init_ok = 1;
            if (stmt->data.for_stmt.init) {
                init_ok = sema_check_stmt(ctx, stmt->data.for_stmt.init);
            }
            
            int cond_ok = 1;
            if (stmt->data.for_stmt.condition) {
                cond_ok = sema_check_expr(ctx, stmt->data.for_stmt.condition);
            }
            
            int update_ok = 1;
            if (stmt->data.for_stmt.update) {
                update_ok = sema_check_expr(ctx, stmt->data.for_stmt.update);
            }
            
            int body_ok = sema_check_stmt(ctx, stmt->data.for_stmt.body);
            
            symbol_table_pop_scope(ctx->symbols);
            return init_ok && cond_ok && update_ok && body_ok;
        }
        
        case AST_STMT_RETURN: {
            if (stmt->data.return_stmt.value) {
                return sema_check_expr(ctx, stmt->data.return_stmt.value);
            }
            return 1;
        }
        
        case AST_STMT_BREAK:
        case AST_STMT_CONTINUE:
            return 1;
            
        case AST_STMT_SWITCH: {
            int expr_ok = sema_check_expr(ctx, stmt->data.switch_stmt.expr);
            int cases_ok = 1;
            for (uint32_t i = 0; i < stmt->data.switch_stmt.case_count; i++) {
                if (!sema_check_stmt(ctx, stmt->data.switch_stmt.cases[i])) {
                    cases_ok = 0;
                }
            }
            return expr_ok && cases_ok;
        }
        
        default:
            return 0;
    }
}

static int sema_check_decl_inner(sema_context_t *ctx, ast_decl_t *decl) {
    if (!decl) return 1;
    
    switch (decl->kind) {
        case AST_DECL_VAR: {
            uint32_t type_id = decl->data.var.type.type_id;
            
            symbol_t *existing = symbol_table_lookup_local(ctx->symbols, decl->name);
            if (existing) {
                error_t err = {
                    .filename = "unknown",
                    .line = decl->line,
                    .column = 1,
                    .kind = ERROR_REDECLARED,
                    .message = "variable already declared",
                };
                error_report(&err);
                ctx->error_count++;
                return 0;
            }
            
            symbol_t *sym = symbol_table_declare(ctx->symbols, decl->name, 
                                                  SYM_VARIABLE, type_id, decl->line);
            if (!sym) {
                ctx->error_count++;
                return 0;
            }
            
            if (decl->data.var.init) {
                return sema_check_expr(ctx, decl->data.var.init);
            }
            return 1;
        }
        
        case AST_DECL_FUNC: {
            symbol_t *existing = symbol_table_lookup_local(ctx->symbols, decl->name);
            if (existing) {
                error_t err = {
                    .filename = "unknown",
                    .line = decl->line,
                    .column = 1,
                    .kind = ERROR_REDECLARED,
                    .message = "function already declared",
                };
                error_report(&err);
                ctx->error_count++;
                return 0;
            }
            
            symbol_t *sym = symbol_table_declare(ctx->symbols, decl->name,
                                                  SYM_FUNCTION,
                                                  decl->data.func.return_type.type_id,
                                                  decl->line);
            if (!sym) {
                ctx->error_count++;
                return 0;
            }
            
            symbol_table_push_scope(ctx->symbols);
            
            for (uint32_t i = 0; i < decl->data.func.param_count; i++) {
                if (decl->data.func.params[i]) {
                    if (!sema_check_decl_inner(ctx, decl->data.func.params[i])) {
                        symbol_table_pop_scope(ctx->symbols);
                        return 0;
                    }
                }
            }
            
            int body_ok = 1;
            if (decl->data.func.body) {
                body_ok = sema_check_stmt(ctx, decl->data.func.body);
            }
            
            symbol_table_pop_scope(ctx->symbols);
            return body_ok;
        }
        
        case AST_DECL_STRUCT: {
            symbol_t *existing = symbol_table_lookup_local(ctx->symbols, decl->name);
            if (existing) {
                error_t err = {
                    .filename = "unknown",
                    .line = decl->line,
                    .column = 1,
                    .kind = ERROR_REDECLARED,
                    .message = "struct already declared",
                };
                error_report(&err);
                ctx->error_count++;
                return 0;
            }
            
            symbol_table_declare(ctx->symbols, decl->name, SYM_STRUCT, 0, decl->line);
            return 1;
        }
        
        case AST_DECL_ENUM: {
            symbol_t *existing = symbol_table_lookup_local(ctx->symbols, decl->name);
            if (existing) {
                error_t err = {
                    .filename = "unknown",
                    .line = decl->line,
                    .column = 1,
                    .kind = ERROR_REDECLARED,
                    .message = "enum already declared",
                };
                error_report(&err);
                ctx->error_count++;
                return 0;
            }
            
            symbol_table_declare(ctx->symbols, decl->name, SYM_ENUM, 0, decl->line);
            return 1;
        }
        
        default:
            return 0;
    }
}

sema_context_t *sema_context_create(arena_t *arena) {
    sema_context_t *ctx = (sema_context_t *)arena_alloc(arena, sizeof(sema_context_t));
    if (!ctx) return NULL;
    
    ctx->symbols = symbol_table_create(arena);
    if (!ctx->symbols) {
        return NULL;
    }
    
    ctx->arena = arena;
    ctx->error_count = 0;
    
    return ctx;
}

void sema_context_destroy(sema_context_t *ctx) {
    if (ctx) {
        symbol_table_destroy(ctx->symbols);
    }
}

int sema_check_decl(sema_context_t *ctx, ast_decl_t *decl) {
    return sema_check_decl_inner(ctx, decl);
}

int sema_check_module(sema_context_t *ctx, ast_decl_t **decls, uint32_t decl_count) {
    for (uint32_t i = 0; i < decl_count; i++) {
        if (!sema_check_decl(ctx, decls[i])) {
            return 0;
        }
    }
    return ctx->error_count == 0;
}
