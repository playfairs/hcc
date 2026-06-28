#include "../../include/error.h"
#include <stdio.h>
#include <stdlib.h>

static const char *error_kind_name(error_kind_t kind) {
    switch (kind) {
        case ERROR_SYNTAX:     return "syntax error";
        case ERROR_SEMANTIC:   return "semantic error";
        case ERROR_TYPE:       return "type error";
        case ERROR_UNDECLARED: return "undeclared identifier";
        case ERROR_REDECLARED: return "redeclared identifier";
        case ERROR_INTERNAL:   return "internal error";
        default:               return "unknown error";
    }
}

void error_report(const error_t *error) {
    fprintf(stderr, "%s:%u:%u: %s: %s\n",
            error->filename,
            error->line,
            error->column,
            error_kind_name(error->kind),
            error->message);
}

void error_fatal(const error_t *error) {
    error_report(error);
    exit(1);
}
