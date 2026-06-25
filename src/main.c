#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "arena.h"
#include "lexer.h"
#include "parser.h"
#include "sema.h"
#include "ir.h"
#include "codegen.h"

static char *read_file(const char *filename, size_t *size_out) {
    FILE *f = fopen(filename, "rb");
    if (!f) {
        fprintf(stderr, "Error: Cannot open file '%s'\n", filename);
        return NULL;
    }
    
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    char *buffer = (char *)malloc(size + 1);
    if (!buffer) {
        fclose(f);
        return NULL;
    }
    
    size_t read_size = fread(buffer, 1, size, f);
    buffer[read_size] = '\0';
    fclose(f);
    
    *size_out = read_size;
    return buffer;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input.hc> [output.c]\n", argv[0]);
        return 1;
    }
    
    const char *input_file = argv[1];
    const char *output_file = argc > 2 ? argv[2] : "output.c";
    
    size_t source_len = 0;
    char *source = read_file(input_file, &source_len);
    if (!source) {
        return 1;
    }
    
    arena_t arena = arena_create(1024 * 1024 * 10);
    if (!arena.buffer) {
        fprintf(stderr, "Error: Failed to create memory arena\n");
        free(source);
        return 1;
    }
    
    parser_t parser = parser_create(source, source_len, &arena);
    
    ast_decl_t *decl = parser_parse(&parser);
    if (!decl) {
        fprintf(stderr, "Error: Failed to parse input file\n");
        arena_destroy(&arena);
        free(source);
        return 1;
    }
    
    sema_context_t *sema_ctx = sema_context_create(&arena);
    if (!sema_ctx) {
        fprintf(stderr, "Error: Failed to create semantic analysis context\n");
        arena_destroy(&arena);
        free(source);
        return 1;
    }
    
    if (!sema_check_decl(sema_ctx, decl)) {
        fprintf(stderr, "Error: Semantic analysis failed with %u error(s)\n", 
                sema_ctx->error_count);
        sema_context_destroy(sema_ctx);
        arena_destroy(&arena);
        free(source);
        return 1;
    }
    
    ast_decl_t **decls = (ast_decl_t **)arena_alloc(&arena, sizeof(ast_decl_t *));
    if (!decls) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        sema_context_destroy(sema_ctx);
        arena_destroy(&arena);
        free(source);
        return 1;
    }
    decls[0] = decl;
    
    ir_module_t *ir = ir_generate(&arena, decls, 1);
    if (!ir) {
        fprintf(stderr, "Error: IR generation failed\n");
        sema_context_destroy(sema_ctx);
        arena_destroy(&arena);
        free(source);
        return 1;
    }
    
    FILE *out = fopen(output_file, "w");
    if (!out) {
        fprintf(stderr, "Error: Cannot open output file '%s'\n", output_file);
        sema_context_destroy(sema_ctx);
        arena_destroy(&arena);
        free(source);
        return 1;
    }
    
    if (!codegen_c(out, ir)) {
        fprintf(stderr, "Error: Code generation failed\n");
        fclose(out);
        sema_context_destroy(sema_ctx);
        arena_destroy(&arena);
        free(source);
        return 1;
    }
    
    fclose(out);
    
    printf("Successfully compiled '%s' to '%s'\n", input_file, output_file);
    
    sema_context_destroy(sema_ctx);
    arena_destroy(&arena);
    free(source);
    
    return 0;
}
