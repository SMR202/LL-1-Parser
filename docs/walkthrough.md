# LL(1) Parser — Walkthrough

## What Was Built
A complete LL(1) predictive parser in C++ across 7 modules:

| Module | File | Purpose |
|--------|------|---------|
| Grammar | `grammar.h/.cpp` | CFG reading, left factoring, left recursion removal |
| FIRST/FOLLOW | `first_follow.h/.cpp` | Set computation via fixed-point iteration |
| Parser | `parser.h/.cpp` | LL(1) table + stack-based parsing |
| Stack | `stack.h/.cpp` | Custom stack using vector |
| Tree | `tree.h/.cpp` | Parse tree with ASCII-art display |
| Error Handler | `error_handler.h/.cpp` | Panic mode recovery |
| Main | `main.cpp` | Entry point, orchestration, file output |

## Test Results

### Grammar 1 (Simple — epsilon productions)
- ✅ No transformation needed
- ✅ FIRST/FOLLOW correct: `FIRST(Start) = {a, b}`, `FOLLOW(First) = {b}`
- ✅ Grammar IS LL(1)
- ✅ `a b` and `b` both accepted with correct parse trees

### Grammar 2 (Expression — left recursion)
- ✅ Left recursion removed: `Expr -> Term ExprPrime`, `ExprPrime -> + Term ExprPrime | epsilon`
- ✅ FIRST/FOLLOW match expected values
- ✅ Grammar IS LL(1)
- ✅ All 5 valid strings accepted: `id + id * id`, `( id + id ) * id`, etc.
- ✅ Parsing trace matches assignment example exactly

### Grammar 3 (Statement — left factoring)
- ✅ Left factored: `Stmt -> a | if Cond then Stmt StmtPrime`, `StmtPrime -> epsilon | else Stmt`
- ✅ LL(1) conflict correctly detected (dangling else)
- ✅ `if b then a` and `a` accepted correctly

### Grammar 4 (Indirect left recursion)
- ✅ Indirect left recursion correctly resolved via substitution
- ✅ `Alpha -> b d AlphaPrime | AlphaPrime`, `AlphaPrime -> c AlphaPrime | a d AlphaPrime | epsilon`
- ✅ LL(1) conflicts correctly detected

### Error Handling
- ✅ `id + * id`: "Unexpected '*', Expected: ( or id", skips `*`, continues
- ✅ `( id`: "Expected ')', found '$'", inserts missing `)`
- ✅ `+ id`: "Unexpected '+', Expected: ( or id", skips `+`, continues
- ✅ All errors report position, expected vs found, and recovery action

## How to Run
```bash
g++ -std=c++17 -Wall -o parser src/*.cpp
.\parser.exe input/grammar2.txt input/input_valid.txt
```
