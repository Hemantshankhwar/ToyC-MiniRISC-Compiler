# ----------------------------------------------------------------
# Makefile for Mini Toy-C Compiler → MiniRISC Assembly
# Requires: flex, bison, gcc  (Homebrew on macOS)
# ----------------------------------------------------------------
#
# Directory layout:
#   src/    — handwritten source code (.c, .h, .l, .y)
#   build/  — all generated / compiled files (.o, lex.yy.c, parser.tab.c)
#   tests/  — Toy-C test programs (.tc)
#   output/ — compiler runtime output (tokens, AST, TAC, assembly)
# ----------------------------------------------------------------

CC       = gcc
CFLAGS   = -Wall -Wno-unused-function -g -I src -I build

# Detect Homebrew bison/flex (macOS ships outdated versions)
BISON    := $(shell command -v /opt/homebrew/opt/bison/bin/bison 2>/dev/null || command -v /usr/local/opt/bison/bin/bison 2>/dev/null || echo bison)
FLEX     := $(shell command -v /opt/homebrew/opt/flex/bin/flex 2>/dev/null || command -v /usr/local/opt/flex/bin/flex 2>/dev/null || echo flex)

TARGET   = compiler

# Handwritten sources (in src/)
SRC_FILES = main.c ast.c symtab.c semantic.c tac.c optimizer.c codegen.c
SRC_OBJS  = $(addprefix build/, $(SRC_FILES:.c=.o))

# Generated sources (in build/)
GEN_OBJS  = build/parser.tab.o build/lex.yy.o

ALL_OBJS  = $(SRC_OBJS) $(GEN_OBJS)

.PHONY: all clean test

all: $(TARGET)

# ---- Generated sources ----

# Bison: generate parser into build/
build/parser.tab.c build/parser.tab.h: src/parser.y | build
	$(BISON) -d -v -o build/parser.tab.c src/parser.y

# Flex: generate lexer into build/ (needs parser.tab.h for token defines)
build/lex.yy.c: src/lexer.l build/parser.tab.h | build
	$(FLEX) -o build/lex.yy.c src/lexer.l

# ---- Compile rules ----

# Compile handwritten src/*.c → build/*.o
build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

# Compile generated flex output
build/lex.yy.o: build/lex.yy.c | build
	$(CC) $(CFLAGS) -Wno-unused-function -c $< -o $@

# Compile generated bison output
build/parser.tab.o: build/parser.tab.c | build
	$(CC) $(CFLAGS) -c $< -o $@

# Create build directory
build:
	mkdir -p build

# ---- Link ----
$(TARGET): $(ALL_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# ---- Run all 5 tests ----
test: $(TARGET)
	@mkdir -p output
	@for t in tests/test1.tc tests/test2.tc tests/test3.tc tests/test4.tc tests/test5.tc; do \
		echo "\n========== Compiling $$t =========="; \
		./$(TARGET) $$t; \
		echo ""; \
	done

# ---- Clean ----
clean:
	rm -f $(TARGET)
	rm -rf build output
