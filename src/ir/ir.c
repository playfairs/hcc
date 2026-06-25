#include "ir.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static ir_expr_t *ir_lower_expr(arena_t *arena, ast_expr_t *expr);
static ir_stmt_t *ir_lower_stmt(arena_t *arena, ast_stmt_t *stmt);

static ir_expr_t *ir_lower_expr(arena_t *arena, ast_expr_t *expr) {
    if (!expr) return NULL;
    
    ir_expr_t *ir_expr = (ir_expr_t *)arena_alloc(arena, sizeof(ir_expr_t));
    if (!ir_expr) return NULL;
    
    switch (expr->kind) {
        case AST_EXPR_NUMBER: {
            ir_expr->kind = IR_EXPR_LITERAL;
            ir_expr->data.literal_value = expr->data.i64_value;
            return ir_expr;
        }
        
        case AST_EXPR_STRING: {
            ir_expr->kind = IR_EXPR_LITERAL;
            ir_expr->data.literal_value = (int64_t)(uintptr_t)expr->data.string_value;
            return ir_expr;
        }
        
        case AST_EXPR_IDENT: {
            ir_expr->kind = IR_EXPR_VAR;
            ir_expr->data.var_name = expr->data.ident_name;
            return ir_expr;
        }
        
        case AST_EXPR_BINARY: {
            ir_expr->kind = IR_EXPR_BINARY;
            ir_expr->data.binary.op = expr->data.binary.op;
            ir_expr->data.binary.left = ir_lower_expr(arena, expr->data.binary.left);
            ir_expr->data.binary.right = ir_lower_expr(arena, expr->data.binary.right);
            return ir_expr;
        }
        
        case AST_EXPR_UNARY: {
            ir_expr->kind = IR_EXPR_UNARY;
            ir_expr->data.unary.op = expr->data.unary.op;
            ir_expr->data.unary.operand = ir_lower_expr(arena, expr->data.unary.operand);
            return ir_expr;
        }
        
        case AST_EXPR_CALL: {
            ir_expr->kind = IR_EXPR_CALL;
            if (expr->data.call.func->kind == AST_EXPR_IDENT) {
                ir_expr->data.call.func_name = expr->data.call.func->data.ident_name;
            }
            
            if (expr->data.call.arg_count > 0) {
                ir_expr_t **args = (ir_expr_t **)arena_alloc(arena,
                                                              expr->data.call.arg_count * sizeof(ir_expr_t *));
                if (args) {
                    for (uint32_t i = 0; i < expr->data.call.arg_count; i++) {
                        args[i] = ir_lower_expr(arena, expr->data.call.args[i]);
                    }
                    ir_expr->data.call.args = args;
                }
            }
            ir_expr->data.call.arg_count = expr->data.call.arg_count;
            return ir_expr;
        }
        
        case AST_EXPR_INDEX:
        case AST_EXPR_MEMBER:
            return NULL;
            
        default:
            return NULL;
    }
}

static ir_stmt_t *ir_lower_stmt(arena_t *arena, ast_stmt_t *stmt) {
    if (!stmt) return NULL;
    
    ir_stmt_t *ir_stmt = (ir_stmt_t *)arena_alloc(arena, sizeof(ir_stmt_t));
    if (!ir_stmt) return NULL;
    
    switch (stmt->kind) {
        case AST_STMT_BLOCK: {
            ir_stmt->kind = IR_STMT_BLOCK;
            if (stmt->data.block.count > 0) {
                ir_stmt_t **stmts = (ir_stmt_t **)arena_alloc(arena,
                                                               stmt->data.block.count * sizeof(ir_stmt_t *));
                if (stmts) {
                    for (uint32_t i = 0; i < stmt->data.block.count; i++) {
                        stmts[i] = ir_lower_stmt(arena, stmt->data.block.stmts[i]);
                    }
                    ir_stmt->data.block.stmts = stmts;
                    ir_stmt->data.block.count = stmt->data.block.count;
                }
            }
            return ir_stmt;
        }
        
        case AST_STMT_EXPR: {
            ir_stmt->kind = IR_STMT_EXPR;
            ir_stmt->data.expr_stmt.expr = ir_lower_expr(arena, stmt->data.expr_stmt.expr);
            return ir_stmt;
        }
        
        case AST_STMT_IF: {
            ir_stmt->kind = IR_STMT_IF;
            ir_stmt->data.if_stmt.condition = ir_lower_expr(arena, stmt->data.if_stmt.condition);
            ir_stmt->data.if_stmt.then_branch = ir_lower_stmt(arena, stmt->data.if_stmt.then_branch);
            ir_stmt->data.if_stmt.else_branch = ir_lower_stmt(arena, stmt->data.if_stmt.else_branch);
            return ir_stmt;
        }
        
        case AST_STMT_WHILE: {
            ir_stmt->kind = IR_STMT_WHILE;
            ir_stmt->data.while_stmt.condition = ir_lower_expr(arena, stmt->data.while_stmt.condition);
            ir_stmt->data.while_stmt.body = ir_lower_stmt(arena, stmt->data.while_stmt.body);
            return ir_stmt;
        }
        
        case AST_STMT_FOR: {
            ir_stmt->kind = IR_STMT_FOR;
            ir_stmt->data.for_stmt.init = ir_lower_stmt(arena, stmt->data.for_stmt.init);
            ir_stmt->data.for_stmt.condition = ir_lower_expr(arena, stmt->data.for_stmt.condition);
            ir_stmt->data.for_stmt.update = ir_lower_expr(arena, stmt->data.for_stmt.update);
            ir_stmt->data.for_stmt.body = ir_lower_stmt(arena, stmt->data.for_stmt.body);
            return ir_stmt;
        }
        
        case AST_STMT_RETURN: {
            ir_stmt->kind = IR_STMT_RETURN;
            ir_stmt->data.return_stmt.value = ir_lower_expr(arena, stmt->data.return_stmt.value);
            return ir_stmt;
        }
        
        case AST_STMT_BREAK: {
            ir_stmt->kind = IR_STMT_BREAK;
            return ir_stmt;
        }
        
        case AST_STMT_CONTINUE: {
            ir_stmt->kind = IR_STMT_CONTINUE;
            return ir_stmt;
        }
        
        case AST_STMT_SWITCH:
        default:
            return NULL;
    }
}

ir_module_t *ir_generate(arena_t *arena, ast_decl_t **decls, uint32_t decl_count) {
    ir_module_t *module = (ir_module_t *)arena_alloc(arena, sizeof(ir_module_t));
    if (!module) return NULL;
    
    uint32_t func_count = 0;
    uint32_t decl_count_total = 0;
    
    for (uint32_t i = 0; i < decl_count; i++) {
        if (decls[i]->kind == AST_DECL_FUNC) {
            func_count++;
        } else {
            decl_count_total++;
        }
    }
    
    if (func_count > 0) {
        module->functions = (ir_func_t **)arena_alloc(arena, func_count * sizeof(ir_func_t *));
    }
    
    if (decl_count_total > 0) {
        module->declarations = (ir_stmt_t **)arena_alloc(arena, decl_count_total * sizeof(ir_stmt_t *));
    }
    
    uint32_t func_idx = 0;
    uint32_t decl_idx = 0;
    
    for (uint32_t i = 0; i < decl_count; i++) {
        if (decls[i]->kind == AST_DECL_FUNC) {
            ir_func_t *ir_func = (ir_func_t *)arena_alloc(arena, sizeof(ir_func_t));
            if (ir_func) {
                ir_func->name = decls[i]->name;
                ir_func->return_type = decls[i]->data.func.return_type.type_id;
                ir_func->param_count = decls[i]->data.func.param_count;
                ir_func->body = ir_lower_stmt(arena, decls[i]->data.func.body);
                
                if (module->functions) {
                    module->functions[func_idx++] = ir_func;
                }
            }
        } else if (decls[i]->kind == AST_DECL_VAR) {
            ir_stmt_t *var_decl = (ir_stmt_t *)arena_alloc(arena, sizeof(ir_stmt_t));
            if (var_decl) {
                var_decl->kind = IR_STMT_VAR_DECL;
                var_decl->data.var_decl.name = decls[i]->name;
                var_decl->data.var_decl.type_id = decls[i]->data.var.type.type_id;
                var_decl->data.var_decl.init = ir_lower_expr(arena, decls[i]->data.var.init);
                
                if (module->declarations) {
                    module->declarations[decl_idx++] = var_decl;
                }
            }
        }
    }
    
    module->function_count = func_idx;
    module->declaration_count = decl_idx;
    module->arena = arena;
    
    return module;
}

void ir_dump(ir_module_t *module) {
    if (!module) return;
    
    printf("IR Module:\n");
    printf("  Functions: %u\n", module->function_count);
    for (uint32_t i = 0; i < module->function_count; i++) {
        if (module->functions[i]) {
            printf("    Function: %s (return_type=%u)\n", 
                   module->functions[i]->name,
                   module->functions[i]->return_type);
        }
    }
    printf("  Declarations: %u\n", module->declaration_count);
}
