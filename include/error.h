#ifndef HCC_ERROR_H
#define HCC_ERROR_H

#include <stdint.h>

typedef enum {
    ERROR_SYNTAX,
    ERROR_SEMANTIC,
    ERROR_TYPE,
    ERROR_UNDECLARED,
    ERROR_REDECLARED,
    ERROR_INTERNAL,
} error_kind_t;

typedef struct {
    const char *filename;
    uint32_t line;
    uint32_t column;
    error_kind_t kind;
    const char *message;
} error_t;

void error_report(const error_t *error);
void error_fatal(const error_t *error);

#endif
