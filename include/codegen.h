#ifndef HCC_CODEGEN_H
#define HCC_CODEGEN_H

#include "ir.h"
#include <stdio.h>

int codegen_c(FILE *out, ir_module_t *module);
int codegen_c_to_file(const char *filename, ir_module_t *module);

#endif
