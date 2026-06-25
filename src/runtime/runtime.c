#include "runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void hcc_print_i64(int64_t value) {
    printf("%lld", (long long)value);
}

void hcc_print_f64(double value) {
    printf("%f", value);
}

void hcc_print_string(const char *str) {
    if (str) {
        printf("%s", str);
    }
}

void hcc_print_char(char c) {
    putchar(c);
}

void *hcc_malloc(size_t size) {
    return malloc(size);
}

void hcc_free(void *ptr) {
    free(ptr);
}

void *hcc_calloc(size_t count, size_t size) {
    return calloc(count, size);
}

void *hcc_realloc(void *ptr, size_t size) {
    return realloc(ptr, size);
}

int64_t hcc_strlen(const char *str) {
    return str ? (int64_t)strlen(str) : 0;
}

void hcc_strcpy(char *dst, const char *src) {
    if (dst && src) {
        strcpy(dst, src);
    }
}

char *hcc_strcat(char *dst, const char *src) {
    if (dst && src) {
        return strcat(dst, src);
    }
    return dst;
}

int64_t hcc_abs_i64(int64_t value) {
    return value < 0 ? -value : value;
}

double hcc_abs_f64(double value) {
    return value < 0.0 ? -value : value;
}
