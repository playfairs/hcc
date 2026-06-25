#ifndef HCC_AST_H
#define HCC_AST_H

#include <stdint.h>

typedef enum {
    AST_DECL_VAR,
    AST_DECL_FUNC,
    AST_DECL_STRUCT,
    AST_DECL_ENUM,
} ast_decl_kind_t;

typedef enum {
    AST_STMT_BLOCK,
    AST_STMT_EXPR,
    AST_STMT_IF,
    AST_STMT_WHILE,
    AST_STMT_FOR,
    AST_STMT_RETURN,
    AST_STMT_BREAK,
    AST_STMT_CONTINUE,
    AST_STMT_SWITCH,
} ast_stmt_kind_t;

typedef enum {
    AST_EXPR_NUMBER,
    AST_EXPR_STRING,
    AST_EXPR_IDENT,
    AST_EXPR_BINARY,
    AST_EXPR_UNARY,
    AST_EXPR_CALL,
    AST_EXPR_INDEX,
    AST_EXPR_MEMBER,
} ast_expr_kind_t;

typedef struct ast_type ast_type_t;
typedef struct ast_expr ast_expr_t;
typedef struct ast_stmt ast_stmt_t;
typedef struct ast_decl ast_decl_t;

struct ast_type {
    uint32_t type_id;
};

struct ast_expr {
    ast_expr_kind_t kind;
    uint32_t line;
    uint32_t column;
    union {
        int64_t i64_value;
        double f64_value;
        const char *string_value;
        const char *ident_name;
        struct {
            ast_expr_t *left;
            ast_expr_t *right;
            int op;
        } binary;
        struct {
            int op;
            ast_expr_t *operand;
        } unary;
        struct {
            ast_expr_t *func;
            ast_expr_t **args;
            uint32_t arg_count;
        } call;
        struct {
            ast_expr_t *array;
            ast_expr_t *index;
        } index_op;
        struct {
            ast_expr_t *object;
            const char *member_name;
        } member;
    } data;
};

struct ast_stmt {
    ast_stmt_kind_t kind;
    uint32_t line;
    union {
        struct {
            ast_stmt_t **stmts;
            uint32_t count;
        } block;
        struct {
            ast_expr_t *expr;
        } expr_stmt;
        struct {
            ast_expr_t *condition;
            ast_stmt_t *then_branch;
            ast_stmt_t *else_branch;
        } if_stmt;
        struct {
            ast_expr_t *condition;
            ast_stmt_t *body;
        } while_stmt;
        struct {
            ast_stmt_t *init;
            ast_expr_t *condition;
            ast_expr_t *update;
            ast_stmt_t *body;
        } for_stmt;
        struct {
            ast_expr_t *value;
        } return_stmt;
        struct {
            ast_expr_t *expr;
            ast_stmt_t **cases;
            uint32_t case_count;
        } switch_stmt;
    } data;
};

struct ast_decl {
    ast_decl_kind_t kind;
    const char *name;
    uint32_t line;
    union {
        struct {
            ast_type_t type;
            ast_expr_t *init;
        } var;
        struct {
            ast_type_t return_type;
            ast_decl_t **params;
            uint32_t param_count;
            ast_stmt_t *body;
        } func;
        struct {
            ast_decl_t **members;
            uint32_t member_count;
        } struct_decl;
        struct {
            ast_decl_t **values;
            uint32_t value_count;
        } enum_decl;
    } data;
};

#endif
