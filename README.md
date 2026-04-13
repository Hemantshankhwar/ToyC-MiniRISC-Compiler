# Mini Compiler for Toy-C Language → MiniRISC Assembly

A complete 6-phase compiler written in **C** using **Flex** (lexer generator) and **Bison** (parser generator) that compiles a subset of C (called **Toy-C**) into assembly code for a hypothetical RISC instruction set called **MiniRISC**.

---

## Quick Start

### Prerequisites

```bash
# macOS (Homebrew)
brew install flex bison gcc

# Linux (Ubuntu/Debian)
sudo apt install flex bison gcc make
```

### Build

```bash
make clean    # Remove previous build artifacts
make          # Build the compiler
```

### Run on a test program

```bash
./compiler tests/test1.tc
```

All phase outputs are printed to stdout and written to the `output/` directory:
- `output/tokens.txt` — Token stream
- `output/ast.txt` — Abstract Syntax Tree
- `output/semantic.txt` — Semantic analysis report
- `output/tac.txt` — Three Address Code (unoptimized)
- `output/tac_optimized.txt` — Three Address Code (optimized)
- `output/assembly.asm` — MiniRISC assembly

### Run all 5 included tests

```bash
make test
```

### Compile your own program

1. Create a new `.tc` file (e.g., `tests/mytest.tc`):
   ```c
   int x, y, result;
   x = 8;
   y = 3;
   result = x * y + 2;
   if (result > 20) {
       result = result - 10;
   }
   ```
2. Run the compiler on it:
   ```bash
   ./compiler tests/mytest.tc
   ```
3. Check the generated outputs in `output/`.

> **Note**: The `output/` directory is overwritten on each run. Copy or rename files if you want to preserve outputs from a previous compilation.

---

## Table of Contents

1. [Architecture Overview](#architecture-overview)
2. [Hypothetical ISA: MiniRISC](#hypothetical-isa-minirisc)
3. [Toy-C Language Specification](#toy-c-language-specification)
4. [Compiler Phases](#compiler-phases)
5. [Project Structure & File Descriptions](#project-structure--file-descriptions)
6. [Tools & Technologies Used](#tools--technologies-used)
7. [Build Instructions](#build-instructions)
8. [Usage](#usage)
9. [Test Programs](#test-programs)
10. [Sample Compilation Walkthrough](#sample-compilation-walkthrough)

---

## Architecture Overview

The compiler follows the classical multi-phase compiler pipeline. Source code flows through six sequential phases, each building upon the output of the previous one:

```
┌──────────────┐     ┌──────────────┐     ┌─────────┐     ┌──────────────────┐
│  Source Code  │────▶│    Lexer      │────▶│  Parser  │────▶│  Abstract Syntax │
│   (.tc file)  │     │  (Flex)       │     │ (Bison)  │     │    Tree (AST)    │
└──────────────┘     └──────────────┘     └─────────┘     └────────┬─────────┘
                      Phase 1: Tokens     Phase 2: Syntax          │
                      output/tokens.txt   output/ast.txt           ▼
                                                          ┌──────────────────┐
                                                          │ Semantic Analysis │
                                                          │   (Type Check,   │
                                                          │  Undeclared Var)  │
                                                          └────────┬─────────┘
                                                                   │ Phase 3
                                                                   ▼
                     ┌──────────────┐     ┌──────────────┐  ┌──────────────────┐
                     │   Assembly    │◀────│  Optimizer   │◀─│  TAC Generator   │
                     │  (MiniRISC)  │     │ (Const Fold, │  │ (Three Address   │
                     │              │     │  CSE, DCE)   │  │     Code)        │
                     └──────────────┘     └──────────────┘  └──────────────────┘
                      Phase 6              Phase 5           Phase 4
                      output/assembly.asm  output/           output/tac.txt
                                           tac_optimized.txt
```

### Data Flow

| Phase | Input | Output | Data Structure |
|-------|-------|--------|----------------|
| 1. Lexical Analysis | Source text | Token stream | Token list (printed to file) |
| 2. Syntax Analysis | Token stream | Abstract Syntax Tree | `ASTNode*` tree |
| 3. Semantic Analysis | AST | Validated AST + Symbol Table | `SymbolEntry` hash table |
| 4. TAC Generation | Validated AST | Three Address Code | `TACInstr*` linked list |
| 5. Optimization | TAC list | Optimized TAC list | `TACInstr*` linked list (modified in-place) |
| 6. Code Generation | Optimized TAC | MiniRISC Assembly | Text output to file |

---

## Hypothetical ISA: MiniRISC

MiniRISC is a **simplified MIPS-like RISC** (Reduced Instruction Set Computer) architecture designed specifically for this compiler project. It features a clean, orthogonal instruction set with register-based operations.

### Registers

| Register | Description |
|----------|-------------|
| `R0` | **Hardwired zero** — always contains the value 0; writes are ignored |
| `R1` – `R7` | **General purpose registers** — 7 registers available for computation |

The register file is intentionally small (8 registers total) to demonstrate register allocation and spilling.

### Instruction Set (15 Instructions)

#### Data Movement

| Instruction | Format | Semantics | Description |
|-------------|--------|-----------|-------------|
| `LOAD` | `LOAD Rd, addr` | `Rd = Memory[addr]` | Load variable from memory into register |
| `STORE` | `STORE Rs, addr` | `Memory[addr] = Rs` | Store register value to memory variable |
| `LI` | `LI Rd, imm` | `Rd = immediate` | Load immediate (constant) value into register |

#### Arithmetic Operations

| Instruction | Format | Semantics | Description |
|-------------|--------|-----------|-------------|
| `ADD` | `ADD Rd, Rs, Rt` | `Rd = Rs + Rt` | Integer addition |
| `SUB` | `SUB Rd, Rs, Rt` | `Rd = Rs - Rt` | Integer subtraction |
| `MUL` | `MUL Rd, Rs, Rt` | `Rd = Rs * Rt` | Integer multiplication |
| `DIV` | `DIV Rd, Rs, Rt` | `Rd = Rs / Rt` | Integer division |

#### Comparison Operations (Set-on-Condition)

| Instruction | Format | Semantics | Description |
|-------------|--------|-----------|-------------|
| `SLT` | `SLT Rd, Rs, Rt` | `Rd = (Rs < Rt) ? 1 : 0` | Set if less than |
| `SGT` | `SGT Rd, Rs, Rt` | `Rd = (Rs > Rt) ? 1 : 0` | Set if greater than |
| `SEQ` | `SEQ Rd, Rs, Rt` | `Rd = (Rs == Rt) ? 1 : 0` | Set if equal |
| `SNE` | `SNE Rd, Rs, Rt` | `Rd = (Rs != Rt) ? 1 : 0` | Set if not equal |

#### Control Flow

| Instruction | Format | Semantics | Description |
|-------------|--------|-----------|-------------|
| `BEQ` | `BEQ Rs, R0, label` | `if (Rs == 0) goto label` | Branch if register equals zero |
| `BNE` | `BNE Rs, R0, label` | `if (Rs != 0) goto label` | Branch if register not zero |
| `J` | `J label` | `goto label` | Unconditional jump |
| `HALT` | `HALT` | Stop execution | Program termination |

### Addressing Mode

- **Register-register**: All arithmetic/comparison operations work on registers
- **Register-memory**: `LOAD` and `STORE` transfer between registers and named memory locations
- **Immediate**: `LI` loads a constant directly into a register
- **Labels**: Branch and jump targets are symbolic labels (e.g., `L1:`, `L2:`)

### Design Rationale

MiniRISC follows standard RISC design principles:
- **Load/Store architecture**: Only `LOAD` and `STORE` access memory; all computation is register-to-register
- **Fixed instruction format**: Three-operand format `(Rd, Rs, Rt)` for uniformity
- **Simple branching**: Branch-on-zero pattern (compare → set → branch) mirrors MIPS convention
- **R0 = 0**: Hardwired zero register simplifies move operations (`ADD Rd, Rs, R0` acts as `MOV Rd, Rs`)

### Register Allocation Strategy

The compiler uses a **greedy register allocator** with **LRU (Least Recently Used) spilling**:

1. When a variable/temporary needs a register, first check if it's already in one
2. If not, try to find a free register (R1–R7)
3. If all registers are occupied, spill the least-recently-used register to memory via `STORE`
4. At branch points and labels, all dirty registers are flushed to memory (conservative approach)

---

## Toy-C Language Specification

### Supported Features

| Feature | Details |
|---------|---------|
| **Data type** | `int` (32-bit signed integer) |
| **Declarations** | `int a, b, c;` — comma-separated variable lists |
| **Arithmetic operators** | `+` (add), `-` (subtract), `*` (multiply), `/` (divide) |
| **Relational operators** | `<` (less than), `>` (greater than), `==` (equal), `!=` (not equal) |
| **Assignment** | `variable = expression;` |
| **If-else** | `if (condition) statement` and `if (condition) statement else statement` |
| **While loop** | `while (condition) statement` |
| **For loop** | `for (init; condition; update) statement` |
| **Blocks** | `{ statement1; statement2; ... }` |
| **Comments** | `// single-line comments` |

### Grammar (EBNF)

```
program       → decl_list stmt_list | stmt_list | decl_list
decl_list     → declaration | decl_list declaration
declaration   → 'int' id_list ';'
id_list       → ID | id_list ',' ID

stmt_list     → statement | stmt_list statement
statement     → assign_stmt | if_stmt | while_stmt | for_stmt | block
block         → '{' stmt_list '}' | '{' '}'

assign_stmt   → ID '=' expression ';'
if_stmt       → 'if' '(' expression ')' statement
              | 'if' '(' expression ')' statement 'else' statement
while_stmt    → 'while' '(' expression ')' statement
for_stmt      → 'for' '(' for_assign ';' expression ';' for_assign ')' statement
for_assign    → ID '=' expression

expression    → arith_expr
              | arith_expr '<' arith_expr
              | arith_expr '>' arith_expr
              | arith_expr '==' arith_expr
              | arith_expr '!=' arith_expr

arith_expr    → term | arith_expr '+' term | arith_expr '-' term
term          → factor | term '*' factor | term '/' factor
factor        → ID | NUMBER | '(' expression ')'
```

### Limitations

- No functions or procedures (single flat program scope)
- No arrays or pointers
- No `char`, `float`, or other data types
- No `do-while` loops or `switch` statements
- No increment/decrement operators (`++`, `--`)

---

## Compiler Phases

### Phase 1: Lexical Analysis (Tokenization)

**File**: `lexer.l` (Flex specification)

The lexer reads the source file character by character and groups characters into **tokens** — the smallest meaningful units of the language.

**Token types recognized**:
- **Keywords**: `int`, `if`, `else`, `while`, `for`
- **Identifiers**: Variable names matching `[a-zA-Z_][a-zA-Z0-9_]*`
- **Integer literals**: Sequences of digits `[0-9]+`
- **Operators**: `+`, `-`, `*`, `/`, `<`, `>`, `==`, `!=`, `=`
- **Delimiters**: `;`, `,`, `(`, `)`, `{`, `}`
- **Comments**: `//...` (skipped)
- **Whitespace**: spaces, tabs, newlines (skipped)

Each token is logged as `<TOKEN_TYPE, "lexeme">` to both stdout and `output/tokens.txt`.

**Example**:
```
Input:  int a, b;
Output: <INT_KW, "int"> <ID, "a"> <COMMA, ","> <ID, "b"> <SEMI, ";">
```

---

### Phase 2: Syntax Analysis (Parsing)

**File**: `parser.y` (Bison grammar specification)

The parser consumes the token stream and verifies it conforms to the Toy-C grammar. It simultaneously builds an **Abstract Syntax Tree (AST)** — a hierarchical representation of the program structure.

- Uses **LALR(1) parsing** (provided by Bison)
- Resolves the **dangling else** ambiguity using precedence declarations
- Reports syntax errors with line numbers
- Builds AST using constructor functions from `ast.c`

**AST Node Types**:
```
NODE_PROGRAM   — Root of the program
NODE_DECL      — Variable declaration (int a, b, c;)
NODE_ASSIGN    — Assignment statement (a = expr;)
NODE_IF        — If/if-else statement
NODE_WHILE     — While loop
NODE_FOR       — For loop
NODE_BINOP     — Binary operation (a + b, x < y)
NODE_ID        — Variable reference
NODE_NUM       — Integer literal
NODE_STMTLIST  — Block of statements { ... }
```

**Output**: Tree dump to `output/ast.txt`

---

### Phase 3: Semantic Analysis

**File**: `semantic.c`

Walks the AST and performs static checks that the grammar cannot express:

1. **Undeclared variable detection**: Reports an error if a variable is used but never declared with `int`
2. **Duplicate declaration detection**: Reports an error if a variable is declared more than once
3. **Assignment target validation**: Ensures the left-hand side of `=` is a declared variable
4. **Type consistency**: Verifies operands are compatible (all `int` in our language)

Uses the **symbol table** (`symtab.c`) to register declarations and look up variable names.

**Output**: Error list or "passed" to `output/semantic.txt`

---

### Phase 4: Three Address Code (TAC) Generation

**File**: `tac.c`

Converts the AST into a flat linear list of **three-address code** instructions — an intermediate representation where each instruction has at most one operator and up to two operands.

**TAC instruction format**: `result = arg1 op arg2`

**Translation patterns**:

| Source | TAC |
|--------|-----|
| `a = b + c;` | `t1 = b + c` → `a = t1` |
| `if (cond) S1 else S2` | `if_false cond goto L1` → S1 → `goto L2` → `L1:` → S2 → `L2:` |
| `while (cond) body` | `L1:` → cond → `if_false cond goto L2` → body → `goto L1` → `L2:` |
| `for (init; cond; update) body` | init → `L1:` → cond → `if_false goto L2` → body → update → `goto L1` → `L2:` |

Temporaries are named `t1, t2, t3, ...` and labels are named `L1, L2, L3, ...`

**Output**: `output/tac.txt`

---

### Phase 5: Optimization

**File**: `optimizer.c`

Performs four optimization passes on the TAC list, iterating until no more changes are made:

#### 5a. Constant Folding
Evaluates expressions with two constant operands at compile time.
```
Before: t1 = 3 + 5
After:  t1 = 8
```

#### 5b. Constant Propagation
Replaces uses of a temporary that holds a known constant with the constant value itself.
```
Before: t1 = 8          Before: t2 = t1 * x
After:  t1 = 8          After:  t2 = 8 * x
```

#### 5c. Common Sub-Expression Elimination (CSE)
Detects when the same expression is computed twice (with unchanged operands) and reuses the first result.
```
Before: t1 = a + b      Before: t3 = a + b
After:  t1 = a + b      After:  t3 = t1
```

#### 5d. Dead Code Elimination
Removes assignments to temporary variables that are never subsequently read.
```
Before: t1 = 5    (t1 never used after this)
After:  (removed)
```

**Output**: `output/tac_optimized.txt`

---

### Phase 6: Target Code Generation

**File**: `codegen.c`

Translates the optimized TAC into **MiniRISC assembly** instructions.

**Key operations**:

| TAC | MiniRISC Assembly |
|-----|-------------------|
| `t1 = a + b` | `LOAD R1, a` / `LOAD R2, b` / `ADD R3, R1, R2` |
| `a = t1` | `STORE R1, a` |
| `t1 = 5` | `LI R1, 5` |
| `t1 = a < b` | `LOAD R1, a` / `LOAD R2, b` / `SLT R3, R1, R2` |
| `if_false t1 goto L1` | `BEQ R1, R0, L1` |
| `goto L1` | `J L1` |
| (end) | `HALT` |

**Move operation**: `ADD Rd, Rs, R0` simulates `MOV Rd, Rs` since R0 is always 0.

**Output**: `output/assembly.asm`

---

## Project Structure & File Descriptions

```
CompilerProject/
├── Makefile               Build system
├── README.md              This documentation
├── lexer.l                Flex lexer specification (Phase 1)
├── parser.y               Bison parser grammar (Phase 2)
├── ast.h                  AST node type definitions and function prototypes
├── ast.c                  AST node constructors, pretty-printer, and free
├── symtab.h               Symbol table interface
├── symtab.c               Symbol table implementation (hash map with chaining)
├── semantic.h             Semantic analysis interface
├── semantic.c             Semantic analysis implementation (Phase 3)
├── tac.h                  Three Address Code types and interface
├── tac.c                  TAC generation from AST (Phase 4)
├── optimizer.h            Optimizer interface
├── optimizer.c            TAC optimization passes (Phase 5)
├── codegen.h              Code generator interface
├── codegen.c              MiniRISC assembly generation (Phase 6)
├── main.c                 Compiler driver — orchestrates all phases
├── tests/
│   ├── test1.tc           Simple variable declaration and assignment
│   ├── test2.tc           Nested arithmetic expressions
│   ├── test3.tc           If-else branching with relational operators
│   ├── test4.tc           While loop with counter
│   └── test5.tc           For loop + nested if-else + complex expressions
└── output/                Generated output files (created at runtime)
    ├── tokens.txt         Token stream from lexical analysis
    ├── ast.txt            Abstract Syntax Tree dump
    ├── semantic.txt       Semantic analysis report + symbol table
    ├── tac.txt            Three Address Code (unoptimized)
    ├── tac_optimized.txt  Three Address Code (after optimization)
    └── assembly.asm       MiniRISC assembly output
```

### Detailed File Descriptions

#### `ast.h` / `ast.c` — Abstract Syntax Tree

Defines the central data structure of the compiler. Every Toy-C construct is represented as a node in a tree:

- **`ASTNode` struct**: Contains `type` (enum), `name` (for variables), `value` (for numbers), `op` (for operators), and child pointers (`left`, `right`, `cond`, `body`, `init`, `update`, `next`).
- **Constructor functions**: `make_num_node()`, `make_id_node()`, `make_binop_node()`, `make_assign_node()`, `make_decl_node()`, `make_if_node()`, `make_while_node()`, `make_for_node()`, `make_stmtlist_node()`.
- **`append_node()`**: Links nodes into sibling chains via the `->next` pointer.
- **`print_ast()`**: Recursively dumps the tree with indentation for visualization.
- **`free_ast()`**: Recursively frees all nodes.

#### `symtab.h` / `symtab.c` — Symbol Table

A **hash map with separate chaining** for O(1) average-case variable lookup:

- **Hash function**: `h = h * 31 + char` (DJB-style), modulo table size (211, a prime).
- **`sym_insert(name, type, line)`**: Adds a variable. Returns -1 if already exists (duplicate).
- **`sym_lookup(name)`**: Returns the `SymbolEntry*` or NULL if undeclared.
- **`sym_print(fp)`**: Dumps the table contents for debugging.
- **`sym_free()`**: Deallocates all entries.

#### `lexer.l` — Flex Lexer Specification

- Pattern rules map regex patterns to token types.
- Keywords (`int`, `if`, `else`, `while`, `for`) are matched before identifiers to prevent misclassification.
- The `log_token()` function prints each token to stdout and the output file.
- `%option yylineno` enables automatic line counting for error messages.
- Single-line comments (`//...`) are matched and discarded.

#### `parser.y` — Bison Parser Specification

- **`%union`** declares the value types: `int` for numbers, `char*` for identifiers, `ASTNode*` for all non-terminals.
- **Grammar rules** match the Toy-C EBNF, with embedded C actions building AST nodes.
- **Precedence**: `%nonassoc LOWER_THAN_ELSE` + `%nonassoc ELSE` resolves the dangling-else ambiguity.
- **`yyerror()`** reports syntax errors with line numbers.
- **`ast_root`** global variable stores the resulting AST for use by subsequent phases.

#### `semantic.c` — Semantic Analyzer

- **`check_expr()`**: Recursively validates expressions — checks every `NODE_ID` against the symbol table.
- **`check_node()`**: Recursively validates statements — inserts declarations, validates assignments, recurses into control flow.
- **Error reporting**: Collects error messages with descriptive text (e.g., "Undeclared variable 'x'").
- Returns error count (0 = pass, >0 = fail).

#### `tac.c` — Three Address Code Generator

- **Temporary allocation**: `new_temp()` generates `t1, t2, t3, ...`
- **Label allocation**: `new_label()` generates `L1, L2, L3, ...`
- **`gen_expr()`**: Returns the name of the temp/variable holding the expression result.
- **`gen_stmt()`**: Emits TAC for statements; walks sibling chains via `->next`.
- **`TACInstr` linked list**: Each quad stores `(op, arg1, arg2, result)`.
- **`print_tac()`**: Formats TAC for human readability with proper label formatting.

#### `optimizer.c` — Optimization Passes

- **Iterative fixed-point**: Runs all passes in a loop until no changes occur (max 20 iterations for safety).
- **`constant_folding()`**: Scans for binary ops with two numeric operands.
- **`constant_propagation()`**: Forward-propagates known constants within basic blocks.
- **`cse()`**: Forward-scans for duplicate expressions within basic blocks.
- **`dead_code_elimination()`**: Scans for temp assignments never read; removes them from the linked list.

#### `codegen.c` — MiniRISC Code Generator

- **Register descriptor table**: Tracks which variable/temp is in each register (R1–R7).
- **`alloc_reg(name)`**: Finds or allocates a register, loading from memory if needed.
- **`alloc_result_reg(name)`**: Allocates a register for a write destination (no load needed).
- **`spill_lru()`**: When all registers are in use, evicts the least-recently-used one.
- **`flush_all()`**: Writes all dirty registers back to memory at branch points.
- **`release_if_temp(name)`**: Frees registers holding temporaries after use.

#### `main.c` — Compiler Driver

The orchestrator that:
1. Opens the source file and sets up `yyin` for Flex
2. Creates the `output/` directory
3. Runs each phase in sequence with banner headers
4. Stops compilation if parsing or semantic analysis fails
5. Writes all intermediate outputs to the `output/` directory
6. Cleans up memory on exit

---

## Tools & Technologies Used

| Tool | Version | Purpose |
|------|---------|---------|
| **C** | C11 | Implementation language for all compiler components |
| **Flex** | 2.6+ | Lexer generator — converts `lexer.l` regex rules into C scanner code |
| **Bison** | 3.8+ | Parser generator — converts `parser.y` grammar into LALR(1) C parser |
| **GCC** | 14+ | C compiler for building the project |
| **Make** | GNU Make | Build automation |

### Why Flex + Bison?

- **Flex** automates the tedious work of writing a character-by-character scanner. Regex patterns declaratively specify tokens, and Flex generates an efficient DFA-based scanner.
- **Bison** automates parser construction from a formal grammar. It generates an LALR(1) parser with built-in conflict detection and error recovery, far more reliable than hand-written recursive descent for larger grammars.
- Together, they enforce a clean separation between lexical analysis (Phase 1) and syntax analysis (Phase 2).

---

## Build Instructions

### Prerequisites

- **macOS (Homebrew)**:
  ```bash
  brew install flex bison gcc
  ```
  The Makefile automatically detects Homebrew's versions at `/opt/homebrew/opt/`.

- **Linux (Ubuntu/Debian)**:
  ```bash
  sudo apt install flex bison gcc make
  ```

### Building

```bash
cd CompilerProject
make clean   # Remove previous build artifacts
make         # Build the compiler
```

This produces:
- `compiler` — the executable binary
- `parser.tab.c`, `parser.tab.h` — Bison-generated parser
- `lex.yy.c` — Flex-generated lexer

---

## Usage

### Compile a single Toy-C program

```bash
./compiler <source_file.tc>
```

This prints all phase outputs to stdout and writes detailed outputs to the `output/` directory.

### Run all 5 test programs

```bash
make test
```

### Example

```bash
./compiler tests/test1.tc
```

Produces:
- `output/tokens.txt` — Token list
- `output/ast.txt` — AST dump
- `output/semantic.txt` — Semantic report + symbol table
- `output/tac.txt` — Unoptimized Three Address Code
- `output/tac_optimized.txt` — Optimized Three Address Code
- `output/assembly.asm` — Final MiniRISC assembly

---

## Test Programs

### Test 1: Simple Variable Declaration & Assignment (`test1.tc`)
```c
int a, b, c;
a = 5;
b = 10;
c = a + b;
```
**Tests**: Variable declarations, integer literal assignment, basic arithmetic (`+`), assignment statement.

### Test 2: Nested Arithmetic Expressions (`test2.tc`)
```c
int a, b, c, d, e, result;
a = 10; b = 20; c = 3; d = 7; e = 2;
result = (a + b) * (c - d) / e;
```
**Tests**: Operator precedence (`*` before `+`), parenthesized sub-expressions, all four arithmetic operators, temporary chaining.

### Test 3: If-Else Branching (`test3.tc`)
```c
int x, y, max, flag;
x = 15; y = 20; flag = 0;
if (x > y) { max = x; flag = 1; }
else { max = y; flag = 2; }
if (x == y) { flag = 0; }
if (x != y) { flag = flag + 1; }
```
**Tests**: If-else with blocks, if without else, relational operators (`>`, `==`, `!=`), multiple consecutive if statements, conditional branching in TAC and assembly.

### Test 4: While Loop (`test4.tc`)
```c
int i, sum, n;
n = 10; sum = 0; i = 1;
while (i < n) {
    sum = sum + i;
    i = i + 1;
}
```
**Tests**: While loop with `<` condition, loop body with accumulation pattern, back-edge jump in TAC/assembly, variable update within loop.

### Test 5: For Loop + Nested If-Else (`test5.tc`)
```c
int i, total, temp;
total = 0;
for (i = 0; i < 5; i = i + 1) {
    temp = i * 2;
    if (temp > 4) { total = total + temp; }
    else { total = total + 1; }
}
```
**Tests**: For loop (desugared to while pattern), nested if-else inside loop, multiplication, complex control flow with multiple labels and jumps.

---

## Sample Compilation Walkthrough

**Input** (`test1.tc`):
```c
int a, b, c;
a = 5;
b = 10;
c = a + b;
```

### Phase 1: Lexical Analysis → `output/tokens.txt`
```
<INT_KW, "int">
<ID, "a">
<COMMA, ",">
<ID, "b">
<COMMA, ",">
<ID, "c">
<SEMI, ";">
<ID, "a">
<ASSIGN, "=">
<NUMBER, "5">
<SEMI, ";">
...
```

### Phase 2: Syntax Analysis → `output/ast.txt`
```
PROGRAM
  DECL int: a b c
  ASSIGN a =
    NUM(5)
  ASSIGN b =
    NUM(10)
  ASSIGN c =
    BINOP +
      ID(a)
      ID(b)
```

### Phase 3: Semantic Analysis → `output/semantic.txt`
```
--- Symbol Table ---
Name            Type       Declared@Line
--------------------------------------
a               int        0
b               int        0
c               int        0

Semantic analysis passed. No errors.
```

### Phase 4: Three Address Code → `output/tac.txt`
```
t1 = 5
a = t1
t2 = 10
b = t2
t3 = a + b
c = t3
```

### Phase 5: Optimized TAC → `output/tac_optimized.txt`
```
a = 5
b = 10
t3 = a + b
c = t3
```
**Optimizations applied**: Constant propagation eliminated `t1` and `t2` (they just held constants); dead temporaries removed.

### Phase 6: MiniRISC Assembly → `output/assembly.asm`
```asm
; --- MiniRISC Assembly ---
LI R1, 5
STORE R1, a
LI R2, 10
STORE R2, b
ADD R3, R1, R2
ADD R4, R3, R0
STORE R4, c
HALT
```

**Reading the assembly**:
1. `LI R1, 5` — Load immediate 5 into R1
2. `STORE R1, a` — Store R1 to variable `a` in memory
3. `LI R2, 10` — Load immediate 10 into R2
4. `STORE R2, b` — Store R2 to variable `b`
5. `ADD R3, R1, R2` — R3 = R1 + R2 = 5 + 10 = 15
6. `ADD R4, R3, R0` — R4 = R3 + 0 (move R3 to R4 for variable `c`)
7. `STORE R4, c` — Store result to variable `c`
8. `HALT` — End of program

---
