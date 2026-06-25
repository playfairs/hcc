CC = clang
CFLAGS = -std=c23 -Wall -Wextra -Wpedantic -O2 -I./include
SRCDIR = src
OBJDIR = build/obj
BINDIR = build

SOURCES = $(SRCDIR)/main.c \
          $(SRCDIR)/common/arena.c \
          $(SRCDIR)/common/error.c \
          $(SRCDIR)/common/symbol.c \
          $(SRCDIR)/lexer/lexer.c \
          $(SRCDIR)/parser/parser.c \
          $(SRCDIR)/ast/ast.c \
          $(SRCDIR)/sema/sema.c \
          $(SRCDIR)/ir/ir.c \
          $(SRCDIR)/codegen/codegen.c \
          $(SRCDIR)/runtime/runtime.c

OBJECTS = $(SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
TARGET = $(BINDIR)/hcc

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJECTS)
	mkdir -p $(BINDIR)
	$(CC) $(CFLAGS) $^ -o $@

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJDIR) $(TARGET)

run: $(TARGET)
	./$(TARGET)
