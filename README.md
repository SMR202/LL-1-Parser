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
```bash
# Test with expression grammar and valid inputs
./parser input/grammar2.txt input/input_valid.txt

# Test with simple grammar
./parser input/grammar1.txt input/input_edge_cases.txt

# Test with statement grammar (left factoring)
./parser input/grammar3.txt input/input_valid.txt

# Test error handling
./parser input/grammar2.txt input/input_errors.txt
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

| File | Description | Demonstrates |
|------|-------------|-------------|
| `grammar1.txt` | Simple grammar | Epsilon productions, basic parsing |
| `grammar2.txt` | Expression grammar | Left recursion removal |
| `grammar3.txt` | Statement grammar | Left factoring (if/then/else) |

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
