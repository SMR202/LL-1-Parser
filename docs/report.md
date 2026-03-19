# CS4031 - Compiler Construction
# Assignment 02: LL(1) Parser Design & Implementation

**Team Members:**
- 23i-0634 — Muhammad Sameer
- 23i-0650 — Muhammad Omer

**Section:** D  
**Language:** C++ (C++17)  
**Date:** Spring 2026

---

## 1. Introduction

This report documents our implementation of a complete **LL(1) predictive parser** in C++. An LL(1) parser is a top-down parser that reads input **L**eft-to-right, produces a **L**eftmost derivation, and uses **1** lookahead symbol to decide which production to apply.

The parser takes a Context-Free Grammar (CFG) as input, transforms it to make it suitable for LL(1) parsing, computes the necessary FIRST and FOLLOW sets, constructs a parsing table, and then parses input strings using a stack-based algorithm. Error recovery and parse tree generation are also implemented.

**Key stages of the pipeline:**
1. Read a CFG from a text file
2. Apply left factoring to remove common prefixes
3. Remove left recursion (both direct and indirect)
4. Compute FIRST and FOLLOW sets
5. Construct the LL(1) parsing table
6. Parse input strings with a stack-based approach
7. Handle errors using panic mode recovery
8. Generate parse trees for accepted strings

---

## 2. Approach

### 2.1 Data Structures

| Structure | Purpose |
|-----------|---------|
| `Production` | Stores a non-terminal's left-hand side (`lhs`) and a vector of alternatives (`rhs`), where each alternative is a vector of symbol strings |
| `Grammar` | Holds the start symbol, ordered list of non-terminals, a map from non-terminal → Production, and a set of terminal symbols |
| `FirstFollow` | Contains two maps: `firstSets[NT] → set<string>` and `followSets[NT] → set<string>` |
| `TableEntry` | Stores one production (lhs + rhs) for a cell in the parsing table, with an `isEmpty` flag |
| `Parser` | Holds the 2D parsing table as `map<string, map<string, TableEntry>>` |
| `Stack` | Custom stack using `std::vector<string>` with standard push/pop/top/isEmpty/display operations |
| `TreeNode` | Parse tree node with a symbol name and vector of child pointers |
| `ParseError` | Stores error position, expected/found symbols, message, and recovery action |

### 2.2 Algorithm Implementation Details

#### Reading the Grammar
- Each line is parsed by splitting on `->` to get the left-hand side and right-hand side
- The right-hand side is split on `|` to get alternatives
- Each alternative is tokenized into whitespace-separated symbols
- `@` is automatically treated as `epsilon`
- If a non-terminal appears on multiple lines, its alternatives are merged

#### Left Factoring
- For each non-terminal, alternatives are grouped by their first symbol
- If multiple alternatives share a common prefix, the **longest common prefix** is found
- A new non-terminal (`XPrime`) is created for the differing suffixes
- The original alternatives are replaced with `prefix XPrime`
- Process repeats until no more common prefixes exist

#### Left Recursion Removal (Direct)
For a non-terminal `A` with productions `A -> Aα₁ | Aα₂ | ... | β₁ | β₂ | ...`:
- Create `A -> β₁A' | β₂A' | ...`
- Create `A' -> α₁A' | α₂A' | ... | epsilon`

#### Left Recursion Removal (Indirect)
We use the standard textbook algorithm:
1. Order all non-terminals: A₁, A₂, ..., Aₙ
2. For i = 1 to n:
   - For j = 1 to i-1:
     - If Aᵢ → Aⱼγ exists and Aⱼ → δ₁ | δ₂ | ..., replace with Aᵢ → δ₁γ | δ₂γ | ...
   - Remove direct left recursion from Aᵢ

This correctly handles cases like Grammar 4 where `Alpha -> Start d` creates an indirect cycle.

#### FIRST Set Computation
Uses fixed-point iteration:
- If X is a terminal: FIRST(X) = {X}
- If X → epsilon: add epsilon to FIRST(X)
- If X → Y₁Y₂...Yₙ: add FIRST(Y₁) - {epsilon}; if Y₁ derives epsilon, add FIRST(Y₂) - {epsilon}, etc.
- If all Yᵢ derive epsilon, add epsilon
- Repeat until no changes occur

#### FOLLOW Set Computation
Uses fixed-point iteration:
- Place `$` in FOLLOW(StartSymbol)
- If A → αBβ: add FIRST(β) - {epsilon} to FOLLOW(B)
- If A → αB or β derives epsilon: add FOLLOW(A) to FOLLOW(B)
- Repeat until no changes occur

#### LL(1) Table Construction
For each production A → α:
1. For each terminal `a` in FIRST(α): set M[A, a] = A → α
2. If epsilon ∈ FIRST(α): for each `b` in FOLLOW(A), set M[A, b] = A → α
3. If any cell gets two entries, report an LL(1) conflict

#### Parsing Algorithm
Uses a stack initialized with `[$, StartSymbol]`:
1. X = top of stack, a = current input symbol
2. If X = a = $: Accept
3. If X = a: pop and advance input (Match)
4. If X is non-terminal: look up M[X, a], pop X, push RHS in reverse order
5. Otherwise: Error

### 2.3 Design Decisions
- **Multi-character non-terminals**: We use names like `ExprPrime` instead of `E'` since the assignment requires multi-character names starting with uppercase
- **Symbols are strings**: Both terminals and non-terminals are stored as `std::string`, distinguished by checking if a symbol exists as a key in the productions map
- **Parse tree built during parsing**: Tree nodes are maintained on a parallel stack alongside the parsing stack
- **Output to both console and files**: All results are displayed on screen and saved to `output/` directory

### 2.4 Error Recovery Strategy
We implemented **Panic Mode Recovery** with two strategies:

1. **Empty table entry** (non-terminal on stack, no production for current input): Skip the input token and retry. This effectively discards unexpected tokens until the parser finds something it can work with.

2. **Terminal mismatch** (terminal on stack doesn't match input): Pop the terminal from the stack (as if the missing terminal was "inserted"). This handles cases like missing closing parentheses.

Each error records: position, expected vs found, descriptive message, and the recovery action taken.

---

## 3. Challenges

### 3.1 Indirect Left Recursion
The biggest challenge was correctly implementing indirect left recursion removal. The order in which non-terminals are processed matters — we must substitute `Aⱼ`'s productions into `Aᵢ` for all j < i before removing direct left recursion from `Aᵢ`. Getting the epsilon handling right during substitution (when Aⱼ → epsilon, and we substitute into Aᵢ → Aⱼγ, the result should just be γ) required careful coding.

### 3.2 Parse Tree Construction During Parsing
Building the parse tree alongside stack-based parsing was tricky. We maintain a parallel stack of `TreeNode*` pointers. When a non-terminal is expanded, its children are created and pushed onto both the parse stack (in reverse for correct processing order) and added to the tree node's children list (in forward order for correct display). Getting the ordering right required reversing the children after they were added.

### 3.3 Left Factoring with Multiple Passes
Left factoring sometimes requires multiple passes — factoring one set of alternatives may reveal new common prefixes. We solved this by running the factoring loop until no changes occur in a complete pass.

### 3.4 FIRST/FOLLOW Fixed-Point Convergence
Both FIRST and FOLLOW sets are computed using a "repeat until no changes" loop. The key subtlety is that FOLLOW depends on FIRST, and FOLLOW entries for one non-terminal can affect FOLLOW entries for others (via the rule: if A → αB and B is at the end, add FOLLOW(A) to FOLLOW(B)). Our implementation correctly handles this by iterating until full convergence.

---

## 4. Test Cases

### 4.1 Grammar 1 — Simple Grammar with Epsilon
```
Start -> First Second
First -> a | epsilon
Second -> b
```
**Tests:** `a b` ✓ (accepted), `b` ✓ (accepted via epsilon), `a` ✗ (error: missing `b`), `a a` ✗ (error), `c` ✗ (error)

### 4.2 Grammar 2 — Expression Grammar (Left Recursion)
```
Expr -> Expr + Term | Term
Term -> Term * Factor | Factor
Factor -> ( Expr ) | id
```
**After transformation:**
```
Expr -> Term ExprPrime
ExprPrime -> + Term ExprPrime | epsilon
Term -> Factor TermPrime
TermPrime -> * Factor TermPrime | epsilon
Factor -> ( Expr ) | id
```
**Tests:**
- `id + id * id` ✓ — basic expression with both operators
- `( id + id ) * id` ✓ — parenthesized sub-expression
- `id * id + id` ✓ — operator precedence test
- `id` ✓ — simplest valid expression
- `( id )` ✓ — single parenthesized id
- `id + * id` ✗ — consecutive operators (1 error detected)
- `id + +` ✗ — double operator (2 errors)
- `( id` ✗ — missing closing parenthesis (1 error, recovery inserts `)`)
- `+ id` ✗ — starts with operator (1 error, recovery skips `+`)

### 4.3 Grammar 3 — Statement Grammar (Left Factoring + Dangling Else)
```
Stmt -> if Cond then Stmt | if Cond then Stmt else Stmt | a
Cond -> b
```
**After left factoring:**
```
Stmt -> a | if Cond then Stmt StmtPrime
StmtPrime -> epsilon | else Stmt
Cond -> b
```
**Note:** This grammar has a known LL(1) conflict (the dangling else ambiguity). Our parser correctly detects and reports this conflict.

**Tests:** `if b then a` ✓, `a` ✓, `if b then if b then a` ✓

### 4.4 Grammar 4 — Indirect Left Recursion
```
Start -> Alpha a | b
Alpha -> Alpha c | Start d | epsilon
```
**After transformation:**
```
Start -> Alpha a | b
Alpha -> b d AlphaPrime | AlphaPrime
AlphaPrime -> c AlphaPrime | a d AlphaPrime | epsilon
```
The indirect recursion (`Alpha -> Start d -> Alpha a d`) is correctly resolved by first substituting Start's productions into Alpha, then removing direct left recursion.

**Note:** This grammar also has LL(1) conflicts after transformation, which are correctly detected.

---

## 5. Verification

### 5.1 FIRST/FOLLOW Verification
We manually computed FIRST and FOLLOW sets for all four grammars and compared them against our program's output:

| Non-Terminal | Expected FIRST | Program Output | ✓/✗ |
|---|---|---|---|
| Expr | { (, id } | { (, id } | ✓ |
| ExprPrime | { +, ε } | { +, epsilon } | ✓ |
| Term | { (, id } | { (, id } | ✓ |
| TermPrime | { *, ε } | { *, epsilon } | ✓ |
| Factor | { (, id } | { (, id } | ✓ |

| Non-Terminal | Expected FOLLOW | Program Output | ✓/✗ |
|---|---|---|---|
| Expr | { $, ) } | { $, ) } | ✓ |
| ExprPrime | { $, ) } | { $, ) } | ✓ |
| Term | { +, $, ) } | { $, ), + } | ✓ |
| TermPrime | { +, $, ) } | { $, ), + } | ✓ |
| Factor | { *, +, $, ) } | { $, ), *, + } | ✓ |

### 5.2 Parsing Trace Verification
We compared the parsing trace for `id + id $` against the example trace given in the assignment specification. Our output matches step-by-step:
- Step 1: Expr → Term ExprPrime ✓
- Step 2: Term → Factor TermPrime ✓
- Step 3: Factor → id ✓
- Step 4: Match id ✓
- ... (all subsequent steps match)

### 5.3 Error Recovery Verification
- `id + * id`: Error correctly detected at position 3 (unexpected `*`), skipped, parsing continues and finishes with 1 error
- `( id`: Missing `)` detected at end of input, inserted by recovery, parsing completes with 1 error
- `+ id`: Unexpected `+` at position 1, skipped, then `id` parsed normally, 1 error

### 5.4 Grammar Transformation Verification
- Left factoring on Grammar 3 produces the expected `StmtPrime` non-terminal
- Left recursion removal on Grammar 2 matches the textbook transformation exactly
- Indirect left recursion on Grammar 4 correctly substitutes and eliminates the cycle

---

## 6. Sample Outputs

### 6.1 Expression Grammar — Parsing `id + id * id`
```
Step  Stack                               Input                   Action
------------------------------------------------------------------------------------------
1     $ Expr                              id + id * id $          Expr -> Term ExprPrime
2     $ ExprPrime Term                    id + id * id $          Term -> Factor TermPrime
3     $ ExprPrime TermPrime Factor        id + id * id $          Factor -> id
4     $ ExprPrime TermPrime id            id + id * id $          Match id
5     $ ExprPrime TermPrime               + id * id $             TermPrime -> epsilon
6     $ ExprPrime                         + id * id $             ExprPrime -> + Term ExprPrime
7     $ ExprPrime Term +                  + id * id $             Match +
8     $ ExprPrime Term                    id * id $               Term -> Factor TermPrime
9     $ ExprPrime TermPrime Factor        id * id $               Factor -> id
10    $ ExprPrime TermPrime id            id * id $               Match id
11    $ ExprPrime TermPrime               * id $                  TermPrime -> * Factor TermPrime
12    $ ExprPrime TermPrime Factor *      * id $                  Match *
13    $ ExprPrime TermPrime Factor        id $                    Factor -> id
14    $ ExprPrime TermPrime id            id $                    Match id
15    $ ExprPrime TermPrime               $                       TermPrime -> epsilon
16    $ ExprPrime                         $                       ExprPrime -> epsilon
17    $                                   $                       Accept

Result: String accepted successfully!
```

### 6.2 Parse Tree for `id + id * id`
```
Expr
├── Term
│   ├── Factor
│   │   └── id
│   └── TermPrime
│       └── epsilon
└── ExprPrime
    ├── +
    ├── Term
    │   ├── Factor
    │   │   └── id
    │   └── TermPrime
    │       ├── *
    │       ├── Factor
    │       │   └── id
    │       └── TermPrime
    │           └── epsilon
    └── ExprPrime
        └── epsilon
```

### 6.3 Error Handling — Parsing `id + * id`
```
Step  Stack                               Input                   Action
------------------------------------------------------------------------------------------
1     $ Expr                              id + * id $             Expr -> Term ExprPrime
2     $ ExprPrime Term                    id + * id $             Term -> Factor TermPrime
3     $ ExprPrime TermPrime Factor        id + * id $             Factor -> id
4     $ ExprPrime TermPrime id            id + * id $             Match id
5     $ ExprPrime TermPrime               + * id $                TermPrime -> epsilon
6     $ ExprPrime                         + * id $                ExprPrime -> + Term ExprPrime
7     $ ExprPrime Term +                  + * id $                Match +
8     $ ExprPrime Term                    * id $                  ERROR: Unexpected '*'
                                                                  Expected: ( or id
                                                                  Skipping '*'
9     $ ExprPrime Term                    id $                    Term -> Factor TermPrime
...
Result: Parsing completed with 1 error(s).

Errors:
  [Error 1] Error at position 3: Unexpected '*'
         Expected: (, id
            Recovery: Skipping '*'
```

---

## 7. Conclusion

### Lessons Learned
1. **Grammar transformations are order-sensitive**: Left factoring should be applied before left recursion removal, and indirect left recursion requires careful ordering of non-terminals.

2. **Fixed-point algorithms are elegant**: Both FIRST and FOLLOW computations use the same "repeat until stable" pattern, which naturally handles complex interdependencies between sets.

3. **Error recovery is a balancing act**: Panic mode is simple to implement but can cascade — skipping one token may cause further errors. The key insight is that having *any* recovery is better than stopping at the first error.

4. **LL(1) limitations are real**: The dangling else problem (Grammar 3) and certain indirect recursion patterns (Grammar 4) produce grammars that aren't LL(1), which our parser correctly detects rather than silently producing wrong results.

5. **Modular design pays off**: Separating the code into grammar, first/follow, parser, stack, tree, and error handler modules made debugging and testing much easier — we could test each component independently before integration.

### Summary
We successfully implemented a complete LL(1) parser in C++ that handles all required features: grammar reading, left factoring, direct and indirect left recursion removal, FIRST/FOLLOW computation, LL(1) table construction with conflict detection, stack-based predictive parsing, panic mode error recovery, and parse tree generation with ASCII art display. The parser was tested with 4 different grammars and multiple valid and invalid input strings.

---

*Report prepared by Muhammad Sameer (23i-0634) and Muhammad Omer (23i-0650), Section D.*
