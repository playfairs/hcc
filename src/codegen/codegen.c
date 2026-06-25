#include "codegen.h"
#include <stdlib.h>

static const char *type_id_to_c_type(uint32_t type_id) {
    switch (type_id) {
        case 1:  return "int8_t";
        case 2:  return "int16_t";
        case 3:  return "int32_t";
        case 4:  return "int64_t";
        case 5:  return "uint8_t";
        case 6:  return "uint16_t";
        case 7:  return "uint32_t";
        case 8:  return "uint64_t";
        case 9:  return "float";
        case 10: return "double";
        case 11: return "void";
        default: return "int";
    }
}

static void codegen_expr(FILE *out, ir_expr_t *expr) {
    if (!expr) return;
    
    switch (expr->kind) {
        case IR_EXPR_LITERAL:
            fprintf(out, "%lld", (long long)expr->data.literal_value);
            break;
            
        case IR_EXPR_VAR:
            fprintf(out, "%s", expr->data.var_name);
            break;
            
        case IR_EXPR_BINARY: {
            fprintf(out, "(");
            codegen_expr(out, expr->data.binary.left);
            
            switch (expr->data.binary.op) {
                case 11: fprintf(out, " + "); break;
                case 12: fprintf(out, " - "); break;
                case 13: fprintf(out, " * "); break;
                case 14: fprintf(out, " / "); break;
                case 15: fprintf(out, " %% "); break;
                case 20: fprintf(out, " & "); break;
                case 21: fprintf(out, " | "); break;
                case 22: fprintf(out, " ^ "); break;
                case 23: fprintf(out, " << "); break;
                case 24: fprintf(out, " >> "); break;
                case 25: fprintf(out, " == "); break;
                case 26: fprintf(out, " != "); break;
                case 27: fprintf(out, " < "); break;
                case 28: fprintf(out, " <= "); break;
                case 29: fprintf(out, " > "); break;
                case 30: fprintf(out, " >= "); break;
                case 31: fprintf(out, " && "); break;
                case 32: fprintf(out, " || "); break;
                default: fprintf(out, " OP "); break;
            }
            
            codegen_expr(out, expr->data.binary.right);
            fprintf(out, ")");
            break;
        }
        
        case IR_EXPR_UNARY: {
            switch (expr->data.unary.op) {
                case 11: fprintf(out, "+"); break;
                case 12: fprintf(out, "-"); break;
                case 19: fprintf(out, "~"); break;
                case 20: fprintf(out, "&"); break;
                case 13: fprintf(out, "*"); break;
                default: break;
            }
            codegen_expr(out, expr->data.unary.operand);
            break;
        }
        
        case IR_EXPR_CALL: {
            fprintf(out, "%s(", expr->data.call.func_name);
            for (uint32_t i = 0; i < expr->data.call.arg_count; i++) {
                if (i > 0) fprintf(out, ", ");
                codegen_expr(out, expr->data.call.args[i]);
            }
            fprintf(out, ")");
            break;
        }
    }
}

static void codegen_stmt(FILE *out, ir_stmt_t *stmt, int indent) {
    if (!stmt) return;
    
    const char *ind = "  ";
    for (int i = 0; i < indent; i++) fprintf(out, "%s", ind);
    
    switch (stmt->kind) {
        case IR_STMT_VAR_DECL: {
            fprintf(out, "%s %s", type_id_to_c_type(stmt->data.var_decl.type_id),
                    stmt->data.var_decl.name);
            if (stmt->data.var_decl.init) {
                fprintf(out, " = ");
                codegen_expr(out, stmt->data.var_decl.init);
            }
            fprintf(out, ";\n");
            break;
        }
        
        case IR_STMT_EXPR: {
            codegen_expr(out, stmt->data.expr_stmt.expr);
            fprintf(out, ";\n");
            break;
        }
        
        case IR_STMT_BLOCK: {
            fprintf(out, "{\n");
            for (uint32_t i = 0; i < stmt->data.block.count; i++) {
                codegen_stmt(out, stmt->data.block.stmts[i], indent + 1);
            }
            for (int i = 0; i < indent; i++) fprintf(out, "%s", ind);
            fprintf(out, "}\n");
            break;
        }
        
        case IR_STMT_IF: {
            fprintf(out, "if (");
            codegen_expr(out, stmt->data.if_stmt.condition);
            fprintf(out, ") ");
            codegen_stmt(out, stmt->data.if_stmt.then_branch, indent);
            if (stmt->data.if_stmt.else_branch) {
                for (int i = 0; i < indent; i++) fprintf(out, "%s", ind);
                fprintf(out, "else ");
                codegen_stmt(out, stmt->data.if_stmt.else_branch, indent);
            }
            break;
        }
        
        case IR_STMT_WHILE: {
            fprintf(out, "while (");
            codegen_expr(out, stmt->data.while_stmt.condition);
            fprintf(out, ") ");
            codegen_stmt(out, stmt->data.while_stmt.body, indent);
            break;
        }
        
        case IR_STMT_FOR: {
            fprintf(out, "for (");
            if (stmt->data.for_stmt.init) {
                fprintf(out, "");
                if (stmt->data.for_stmt.init->kind == IR_STMT_VAR_DECL) {
                    fprintf(out, "%s %s", 
                            type_id_to_c_type(stmt->data.for_stmt.init->data.var_decl.type_id),
                            stmt->data.for_stmt.init->data.var_decl.name);
                    if (stmt->data.for_stmt.init->data.var_decl.init) {
                        fprintf(out, " = ");
                        codegen_expr(out, stmt->data.for_stmt.init->data.var_decl.init);
                    }
                } else if (stmt->data.for_stmt.init->kind == IR_STMT_EXPR) {
                    codegen_expr(out, stmt->data.for_stmt.init->data.expr_stmt.expr);
                }
            }
            fprintf(out, "; ");
            if (stmt->data.for_stmt.condition) {
                codegen_expr(out, stmt->data.for_stmt.condition);
            }
            fprintf(out, "; ");
            if (stmt->data.for_stmt.update) {
                codegen_expr(out, stmt->data.for_stmt.update);
            }
            fprintf(out, ") ");
            codegen_stmt(out, stmt->data.for_stmt.body, indent);
            break;
        }
        
        case IR_STMT_RETURN: {
            fprintf(out, "return");
            if (stmt->data.return_stmt.value) {
                fprintf(out, " ");
                codegen_expr(out, stmt->data.return_stmt.value);
            }
            fprintf(out, ";\n");
            break;
        }
        
        case IR_STMT_BREAK: {
            fprintf(out, "break;\n");
            break;
        }
        
        case IR_STMT_CONTINUE: {
            fprintf(out, "continue;\n");
            break;
        }
    }
}

int codegen_c(FILE *out, ir_module_t *module) {
    if (!out || !module) return 0;
    
    fprintf(out, "#include <stdint.h>\n");
    fprintf(out, "#include <stdio.h>\n\n");
    
    for (uint32_t i = 0; i < module->declaration_count; i++) {
        if (module->declarations[i]->kind == IR_STMT_VAR_DECL) {
            fprintf(out, "%s %s", 
                    type_id_to_c_type(module->declarations[i]->data.var_decl.type_id),
                    module->declarations[i]->data.var_decl.name);
            if (module->declarations[i]->data.var_decl.init) {
                fprintf(out, " = ");
                codegen_expr(out, module->declarations[i]->data.var_decl.init);
            }
            fprintf(out, ";\n");
        }
    }
    
    if (module->declaration_count > 0) {
        fprintf(out, "\n");
    }
    
    for (uint32_t i = 0; i < module->function_count; i++) {
        if (!module->functions[i]) continue;
        
        ir_func_t *func = module->functions[i];
        fprintf(out, "%s %s(", type_id_to_c_type(func->return_type), func->name);
        
        for (uint32_t j = 0; j < func->param_count; j++) {
            if (j > 0) fprintf(out, ", ");
            fprintf(out, "int param%u", j);
        }
        
        fprintf(out, ") ");
        
        if (func->body) {
            codegen_stmt(out, func->body, 0);
        } else {
            fprintf(out, ";\n");
        }
        fprintf(out, "\n");
    }
    
    return 1;
}

int codegen_c_to_file(const char *filename, ir_module_t *module) {
    FILE *out = fopen(filename, "w");
    if (!out) return 0;
    
    int result = codegen_c(out, module);
    fclose(out);
    return result;
}
