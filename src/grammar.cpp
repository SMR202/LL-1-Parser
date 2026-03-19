#include "grammar.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

// ============================================================
// Helper: trim whitespace from both ends of a string
// ============================================================
static std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// ============================================================
// Helper: split a string by a delimiter string (e.g., "->", "|")
// ============================================================
static std::vector<std::string> splitByDelimiter(const std::string& s, const std::string& delim) {
    std::vector<std::string> parts;
    size_t pos = 0, found;
    while ((found = s.find(delim, pos)) != std::string::npos) {
        parts.push_back(s.substr(pos, found - pos));
        pos = found + delim.size();
    }
    parts.push_back(s.substr(pos));
    return parts;
}

// ============================================================
// Helper: split a string into whitespace-separated tokens
// ============================================================
static std::vector<std::string> tokenize(const std::string& s) {
    std::vector<std::string> tokens;
    std::istringstream iss(s);
    std::string tok;
    while (iss >> tok) {
        tokens.push_back(tok);
    }
    return tokens;
}

// ============================================================
// Read grammar from a text file
// Format: NonTerminal -> alt1 | alt2 | ...
// ============================================================
bool Grammar::readFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open grammar file: " << filename << std::endl;
        return false;
    }

    std::string line;
    bool first = true;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;  // skip blank lines

        // Split by "->"
        std::vector<std::string> parts = splitByDelimiter(line, "->");
        if (parts.size() < 2) {
            std::cerr << "Error: Invalid production format: " << line << std::endl;
            continue;
        }

        std::string lhs = trim(parts[0]);
        // Rejoin everything after the first "->" in case "->" appears in symbols
        std::string rhsStr = trim(parts[1]);
        for (size_t i = 2; i < parts.size(); i++) {
            rhsStr += "->" + parts[i];
        }

        // Split alternatives by "|"
        std::vector<std::string> alternatives = splitByDelimiter(rhsStr, "|");

        Production prod;
        prod.lhs = lhs;
        for (auto& alt : alternatives) {
            std::vector<std::string> symbols = tokenize(trim(alt));
            // Treat "@" as "epsilon"
            for (auto& sym : symbols) {
                if (sym == "@") sym = "epsilon";
            }
            if (!symbols.empty()) {
                prod.rhs.push_back(symbols);
            }
        }

        // If this non-terminal was already seen, merge alternatives
        if (productions.find(lhs) != productions.end()) {
            for (auto& alt : prod.rhs) {
                productions[lhs].rhs.push_back(alt);
            }
        } else {
            productions[lhs] = prod;
            nonTerminals.push_back(lhs);
        }

        if (first) {
            startSymbol = lhs;
            first = false;
        }
    }

    file.close();
    collectTerminals();
    return true;
}

// ============================================================
// Collect all terminal symbols from the grammar
// ============================================================
void Grammar::collectTerminals() {
    terminals.clear();
    for (auto& nt : nonTerminals) {
        for (auto& alt : productions[nt].rhs) {
            for (auto& sym : alt) {
                if (sym != "epsilon" && !isNonTerminal(sym)) {
                    terminals.insert(sym);
                }
            }
        }
    }
}

// ============================================================
// Check if a symbol is a non-terminal
// ============================================================
bool Grammar::isNonTerminal(const std::string& symbol) const {
    return productions.find(symbol) != productions.end();
}

// ============================================================
// Check if a symbol is a terminal
// ============================================================
bool Grammar::isTerminal(const std::string& symbol) const {
    return symbol != "epsilon" && symbol != "$" && !isNonTerminal(symbol);
}

// ============================================================
// Generate a new unique non-terminal name
// e.g., "Expr" -> "ExprPrime", then "ExprPrimePrime", etc.
// ============================================================
std::string Grammar::newNonTerminal(const std::string& base) {
    std::string name = base + "Prime";
    while (productions.find(name) != productions.end()) {
        name += "Prime";
    }
    return name;
}

// ============================================================
// Display the current grammar
// ============================================================
void Grammar::display() const {
    for (auto& nt : nonTerminals) {
        auto it = productions.find(nt);
        if (it == productions.end()) continue;
        const Production& prod = it->second;
        std::cout << prod.lhs << " -> ";
        for (size_t i = 0; i < prod.rhs.size(); i++) {
            if (i > 0) std::cout << " | ";
            for (size_t j = 0; j < prod.rhs[i].size(); j++) {
                if (j > 0) std::cout << " ";
                std::cout << prod.rhs[i][j];
            }
        }
        std::cout << std::endl;
    }
}

// ============================================================
// LEFT FACTORING
// ============================================================

// Find the longest common prefix among a set of alternatives
std::vector<std::string> Grammar::longestCommonPrefix(
    const std::vector<std::vector<std::string>>& alternatives) {
    if (alternatives.size() < 2) return {};

    // Start with the first alternative as candidate prefix
    std::vector<std::string> prefix;
    size_t minLen = alternatives[0].size();
    for (size_t i = 1; i < alternatives.size(); i++) {
        minLen = std::min(minLen, alternatives[i].size());
    }

    for (size_t pos = 0; pos < minLen; pos++) {
        std::string sym = alternatives[0][pos];
        bool allMatch = true;
        for (size_t i = 1; i < alternatives.size(); i++) {
            if (alternatives[i][pos] != sym) {
                allMatch = false;
                break;
            }
        }
        if (allMatch) {
            prefix.push_back(sym);
        } else {
            break;
        }
    }
    return prefix;
}

// Apply left factoring to one non-terminal. Returns true if something changed.
bool Grammar::leftFactorOne(const std::string& nt) {
    Production& prod = productions[nt];
    if (prod.rhs.size() < 2) return false;

    // Group alternatives by their first symbol
    std::map<std::string, std::vector<int>> groups;
    for (int i = 0; i < (int)prod.rhs.size(); i++) {
        if (!prod.rhs[i].empty()) {
            groups[prod.rhs[i][0]].push_back(i);
        }
    }

    for (auto& group : groups) {
        if (group.second.size() < 2) continue;

        // Collect the alternatives that share this prefix
        std::vector<std::vector<std::string>> shared;
        for (int idx : group.second) {
            shared.push_back(prod.rhs[idx]);
        }

        auto prefix = longestCommonPrefix(shared);
        if (prefix.empty()) continue;

        // Create a new non-terminal for the factored parts
        std::string newNT = newNonTerminal(nt);

        // Build the new alternatives for newNT (the suffixes)
        Production newProd;
        newProd.lhs = newNT;
        for (auto& alt : shared) {
            std::vector<std::string> suffix(alt.begin() + prefix.size(), alt.end());
            if (suffix.empty()) {
                suffix.push_back("epsilon");
            }
            newProd.rhs.push_back(suffix);
        }

        // Remove the old alternatives and add the factored one
        std::vector<std::vector<std::string>> newRHS;
        std::set<int> removedIndices(group.second.begin(), group.second.end());
        for (int i = 0; i < (int)prod.rhs.size(); i++) {
            if (removedIndices.find(i) == removedIndices.end()) {
                newRHS.push_back(prod.rhs[i]);
            }
        }

        // Add the new factored alternative: prefix + newNT
        std::vector<std::string> factoredAlt = prefix;
        factoredAlt.push_back(newNT);
        newRHS.push_back(factoredAlt);

        prod.rhs = newRHS;

        // Register the new non-terminal
        productions[newNT] = newProd;
        // Insert newNT right after nt in the ordering
        auto pos = std::find(nonTerminals.begin(), nonTerminals.end(), nt);
        nonTerminals.insert(pos + 1, newNT);

        return true;  // Did factoring, need to re-check
    }
    return false;
}

// Apply left factoring repeatedly until no more common prefixes exist
void Grammar::leftFactor() {
    bool changed = true;
    while (changed) {
        changed = false;
        for (auto& nt : nonTerminals) {
            if (leftFactorOne(nt)) {
                changed = true;
                break;  // restart since nonTerminals may have changed
            }
        }
    }
    collectTerminals();
}

// ============================================================
// LEFT RECURSION REMOVAL
// ============================================================

// Remove direct left recursion from a single non-terminal:
// A -> Aα1 | Aα2 | ... | β1 | β2 | ...
// becomes:
// A  -> β1 A' | β2 A' | ...
// A' -> α1 A' | α2 A' | ... | epsilon
void Grammar::removeDirectLeftRecursion(const std::string& nt) {
    Production& prod = productions[nt];

    std::vector<std::vector<std::string>> recursive;    // The α parts
    std::vector<std::vector<std::string>> nonRecursive; // The β parts

    for (auto& alt : prod.rhs) {
        if (!alt.empty() && alt[0] == nt) {
            // Left-recursive: A -> A α
            std::vector<std::string> alpha(alt.begin() + 1, alt.end());
            recursive.push_back(alpha);
        } else {
            nonRecursive.push_back(alt);
        }
    }

    if (recursive.empty()) return;  // No direct left recursion

    // Create new non-terminal A'
    std::string newNT = newNonTerminal(nt);

    // A -> β1 A' | β2 A' | ...
    prod.rhs.clear();
    for (auto& beta : nonRecursive) {
        std::vector<std::string> newAlt;
        if (beta.size() == 1 && beta[0] == "epsilon") {
            // If β is epsilon, then A -> A'
            newAlt.push_back(newNT);
        } else {
            newAlt = beta;
            newAlt.push_back(newNT);
        }
        prod.rhs.push_back(newAlt);
    }

    // If there were no non-recursive alternatives, A can only be A'
    if (nonRecursive.empty()) {
        prod.rhs.push_back({newNT});
    }

    // A' -> α1 A' | α2 A' | ... | epsilon
    Production newProd;
    newProd.lhs = newNT;
    for (auto& alpha : recursive) {
        std::vector<std::string> newAlt = alpha;
        newAlt.push_back(newNT);
        newProd.rhs.push_back(newAlt);
    }
    newProd.rhs.push_back({"epsilon"});

    productions[newNT] = newProd;

    // Insert newNT right after nt in the ordering
    auto pos = std::find(nonTerminals.begin(), nonTerminals.end(), nt);
    if (pos != nonTerminals.end()) {
        nonTerminals.insert(pos + 1, newNT);
    } else {
        nonTerminals.push_back(newNT);
    }
}

// Remove all left recursion (indirect + direct) using the standard algorithm:
// 1. Order non-terminals A1, A2, ..., An
// 2. For i = 1 to n:
//      For j = 1 to i-1:
//        Replace Ai -> Aj γ  with  Ai -> δ1 γ | δ2 γ | ...
//        where Aj -> δ1 | δ2 | ...
//      Remove direct left recursion from Ai
void Grammar::removeLeftRecursion() {
    // Copy the ordered list since we'll be modifying it
    std::vector<std::string> orderedNTs = nonTerminals;

    for (int i = 0; i < (int)orderedNTs.size(); i++) {
        std::string ai = orderedNTs[i];
        if (productions.find(ai) == productions.end()) continue;

        for (int j = 0; j < i; j++) {
            std::string aj = orderedNTs[j];
            if (productions.find(aj) == productions.end()) continue;

            // Look for productions of Ai that start with Aj
            Production& prodI = productions[ai];
            std::vector<std::vector<std::string>> newRHS;

            for (auto& alt : prodI.rhs) {
                if (!alt.empty() && alt[0] == aj) {
                    // Replace: Ai -> Aj γ  =>  Ai -> δ1 γ | δ2 γ | ...
                    std::vector<std::string> gamma(alt.begin() + 1, alt.end());
                    for (auto& delta : productions[aj].rhs) {
                        std::vector<std::string> expanded;
                        if (delta.size() == 1 && delta[0] == "epsilon") {
                            // δ is epsilon, so just use γ
                            if (gamma.empty()) {
                                expanded.push_back("epsilon");
                            } else {
                                expanded = gamma;
                            }
                        } else {
                            expanded = delta;
                            expanded.insert(expanded.end(), gamma.begin(), gamma.end());
                        }
                        newRHS.push_back(expanded);
                    }
                } else {
                    newRHS.push_back(alt);
                }
            }
            prodI.rhs = newRHS;
        }

        // Now remove direct left recursion from Ai
        removeDirectLeftRecursion(ai);
    }

    collectTerminals();
}
