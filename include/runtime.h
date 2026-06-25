#ifndef HCC_RUNTIME_H
#define HCC_RUNTIME_H

#include <stdint.h>
#include <stddef.h>

typedef void (*hcc_fn_t)(void);

void hcc_print_i64(int64_t value);
void hcc_print_f64(double value);
void hcc_print_string(const char *str);
void hcc_print_char(char c);

void *hcc_malloc(size_t size);
void hcc_free(void *ptr);
void *hcc_calloc(size_t count, size_t size);
void *hcc_realloc(void *ptr, size_t size);

int64_t hcc_strlen(const char *str);
void hcc_strcpy(char *dst, const char *src);
char *hcc_strcat(char *dst, const char *src);

int64_t hcc_abs_i64(int64_t value);
double hcc_abs_f64(double value);

#endif
