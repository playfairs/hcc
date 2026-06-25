add_executable(hcc
    main.c
    common/arena.c
    common/error.c
    common/symbol.c
    lexer/lexer.c
    parser/parser.c
    ast/ast.c
    sema/sema.c
    ir/ir.c
    codegen/codegen.c
)

target_include_directories(hcc PRIVATE ${CMAKE_SOURCE_DIR}/include)
