#ifndef HCC_IR_H
#define HCC_IR_H

#include "arena.h"
#include "ast.h"

typedef enum {
    IR_DECL_VAR,
    IR_DECL_FUNC,
    IR_DECL_STRUCT,
    IR_DECL_ENUM,
} ir_decl_kind_t;

typedef enum {
    IR_EXPR_LITERAL,
    IR_EXPR_VAR,
    IR_EXPR_BINARY,
    IR_EXPR_UNARY,
    IR_EXPR_CALL,
} ir_expr_kind_t;

typedef enum {
    IR_STMT_VAR_DECL,
    IR_STMT_EXPR,
    IR_STMT_BLOCK,
    IR_STMT_IF,
    IR_STMT_WHILE,
    IR_STMT_FOR,
    IR_STMT_RETURN,
    IR_STMT_BREAK,
    IR_STMT_CONTINUE,
} ir_stmt_kind_t;

typedef struct ir_expr ir_expr_t;
typedef struct ir_stmt ir_stmt_t;
typedef struct ir_func ir_func_t;
typedef struct ir_module ir_module_t;

struct ir_expr {
    ir_expr_kind_t kind;
    union {
        int64_t literal_value;
        const char *var_name;
        struct {
            ir_expr_t *left;
            ir_expr_t *right;
            int op;
        } binary;
        struct {
            int op;
            ir_expr_t *operand;
        } unary;
        struct {
            const char *func_name;
            ir_expr_t **args;
            uint32_t arg_count;
        } call;
    } data;
};

struct ir_stmt {
    ir_stmt_kind_t kind;
    union {
        struct {
            const char *name;
            uint32_t type_id;
            ir_expr_t *init;
        } var_decl;
        struct {
            ir_expr_t *expr;
        } expr_stmt;
        struct {
            ir_stmt_t **stmts;
            uint32_t count;
        } block;
        struct {
            ir_expr_t *condition;
            ir_stmt_t *then_branch;
            ir_stmt_t *else_branch;
        } if_stmt;
        struct {
            ir_expr_t *condition;
            ir_stmt_t *body;
        } while_stmt;
        struct {
            ir_stmt_t *init;
            ir_expr_t *condition;
            ir_expr_t *update;
            ir_stmt_t *body;
        } for_stmt;
        struct {
            ir_expr_t *value;
        } return_stmt;
    } data;
};

struct ir_func {
    const char *name;
    uint32_t return_type;
    ir_stmt_t **params;
    uint32_t param_count;
    ir_stmt_t *body;
};

struct ir_module {
    ir_func_t **functions;
    uint32_t function_count;
    ir_stmt_t **declarations;
    uint32_t declaration_count;
    arena_t *arena;
};

ir_module_t *ir_generate(arena_t *arena, ast_decl_t **decls, uint32_t decl_count);
void ir_dump(ir_module_t *module);

#endif
