#ifndef GRAMMAR_H
#define GRAMMAR_H

#include <string>
#include <vector>
#include <map>
#include <set>

// A Production is: lhs -> rhs[0] | rhs[1] | ...
// Each rhs alternative is a sequence of symbols (strings).
// Example: Expr -> Expr + Term | Term
//   lhs = "Expr"
//   rhs = { {"Expr", "+", "Term"}, {"Term"} }
struct Production {
    std::string lhs;
    std::vector<std::vector<std::string>> rhs;  // list of alternatives
};

class Grammar {
public:
    std::string startSymbol;
    std::vector<std::string> nonTerminals;             // ordered list
    std::map<std::string, Production> productions;     // non-terminal -> Production
    std::set<std::string> terminals;

    // Read grammar from file. Returns true on success.
    bool readFromFile(const std::string& filename);

    // Apply left factoring to the grammar.
    void leftFactor();

    // Remove left recursion (both direct and indirect).
    void removeLeftRecursion();

    // Print the current grammar.
    void display() const;

    // Check if a symbol is a non-terminal.
    bool isNonTerminal(const std::string& symbol) const;

    // Check if a symbol is a terminal (not a non-terminal, not epsilon, not $).
    bool isTerminal(const std::string& symbol) const;

    // Collect all terminals from current productions.
    void collectTerminals();

private:
    // Helper: generate a unique new non-terminal name based on base (e.g., "ExprPrime").
    std::string newNonTerminal(const std::string& base);

    // Helper: apply left factoring to a single non-terminal.
    // Returns true if any factoring was done.
    bool leftFactorOne(const std::string& nt);

    // Helper: remove direct left recursion from a single non-terminal.
    void removeDirectLeftRecursion(const std::string& nt);

    // Helper: find the longest common prefix among a set of alternatives.
    std::vector<std::string> longestCommonPrefix(
        const std::vector<std::vector<std::string>>& alternatives);
};

#endif
