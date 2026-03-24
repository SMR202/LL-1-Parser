# LL(1) Parser - Compiler Construction Assignment 02

## Team Members
- 23i-0634 - Muhammad Sameer
- 23i-0650 - Muhammad Omer 
- Section: D

## Programming Language
C++ (C++17 standard)

## Compilation Instructions

### Using g++ directly:
```bash
g++ -std=c++17 -Wall -o parser src/main.cpp src/grammar.cpp src/first_follow.cpp src/parser.cpp src/stack.cpp src/tree.cpp src/error_handler.cpp
```

### Using Makefile:
```bash
make
```

## Execution Instructions

```bash
./parser <grammar_file> <input_file>
```

### Examples:

> **Important:** Each grammar has its own input files with matching terminals.  
> Don't mix them — e.g. `input_valid.txt` only works with `grammar2.txt`.

```bash
# Grammar 1 (simple grammar with epsilon) — terminals: a, b
./parser input/grammar1.txt input/grammar1_valid.txt
./parser input/grammar1.txt input/grammar1_errors.txt

# Grammar 2 (expression grammar, left recursion) — terminals: id, +, *, (, )
./parser input/grammar2.txt input/input_valid.txt
./parser input/grammar2.txt input/input_errors.txt
./parser input/grammar2.txt input/input_edge_cases.txt

# Grammar 3 (if/then/else, left factoring) — terminals: if, then, else, a, b
./parser input/grammar3.txt input/grammar3_valid.txt
./parser input/grammar3.txt input/grammar3_errors.txt

# Grammar 4 (indirect left recursion) — terminals: a, b, c, d
./parser input/grammar4.txt input/grammar4_valid.txt
```

## Input File Format

### Grammar File Format
- One production per line
- Format: `NonTerminal -> alternative1 | alternative2 | ...`
- Use `->` as the arrow symbol
- Use `|` to separate alternatives
- Symbols are separated by spaces
- Non-terminals: start with uppercase letter (multi-character, e.g., `Expr`, `Term`)
- Terminals: lowercase letters, operators, keywords (e.g., `id`, `+`, `*`, `(`, `)`)
- Epsilon: use `epsilon` or `@`

**Example grammar file:**
```
Expr -> Expr + Term | Term
Term -> Term * Factor | Factor
Factor -> ( Expr ) | id
```

### Input String File Format
- One input string per line
- Tokens separated by spaces
- Only use terminals defined in the grammar
- Do NOT include `$` at the end (added automatically)

**Example input file:**
```
id + id * id
( id + id ) * id
```

## Sample Grammar Files

| File | Description | Input Files | Demonstrates |
|------|-------------|-------------|-------------|
| `grammar1.txt` | Simple grammar | `grammar1_valid.txt`, `grammar1_errors.txt` | Epsilon productions, basic parsing |
| `grammar2.txt` | Expression grammar | `input_valid.txt`, `input_errors.txt`, `input_edge_cases.txt` | Left recursion removal |
| `grammar3.txt` | Statement grammar | `grammar3_valid.txt`, `grammar3_errors.txt` | Left factoring (if/then/else) |
| `grammar4.txt` | Indirect recursion | `grammar4_valid.txt` | Indirect left recursion removal |

## Output Files
Generated in the `output/` directory:
- `grammar_transformed.txt` - Grammar after left factoring and left recursion removal
- `first_follow_sets.txt` - FIRST and FOLLOW sets in tabular format
- `parsing_trace1.txt` - Step-by-step parsing traces for all input strings
- `parse_trees.txt` - Parse trees for parsed strings

## Features
- Reads CFG from file with flexible format
- Automatic left factoring
- Direct and indirect left recursion removal
- FIRST and FOLLOW set computation (fixed-point iteration)
- LL(1) parsing table construction with conflict detection
- Stack-based predictive parsing with step-by-step trace
- Panic mode error recovery (skips unexpected tokens, inserts missing terminals)
- Parse tree generation with ASCII art display

## Known Limitations
- Grammar with ambiguity (non-LL(1)) will be detected but parsing proceeds with the first production found
- Error recovery uses basic panic mode; some complex error patterns may not recover perfectly
- Input strings must have tokens separated by spaces
