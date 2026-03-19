#include "first_follow.h"
#include <iostream>
#include <iomanip>

// ============================================================
// Compute FIRST sets for all non-terminals
// Uses fixed-point iteration: repeat until no changes.
// ============================================================
void FirstFollow::computeFirst(Grammar& grammar) {
    // Initialize empty FIRST sets for all non-terminals
    for (auto& nt : grammar.nonTerminals) {
        firstSets[nt] = {};
    }

    bool changed = true;
    while (changed) {
        changed = false;
        for (auto& nt : grammar.nonTerminals) {
            Production& prod = grammar.productions[nt];
            for (auto& alt : prod.rhs) {
                // alt is one alternative: a sequence of symbols

                if (alt.size() == 1 && alt[0] == "epsilon") {
                    // Rule: X -> epsilon => add epsilon to FIRST(X)
                    if (firstSets[nt].insert("epsilon").second)
                        changed = true;
                    continue;
                }

                // Process symbols left to right
                bool allDeriveEpsilon = true;
                for (size_t i = 0; i < alt.size(); i++) {
                    std::string sym = alt[i];

                    if (sym == "epsilon") {
                        // epsilon in middle of a sequence — skip it
                        continue;
                    }

                    if (grammar.isTerminal(sym) || sym == "$") {
                        // FIRST of a terminal is itself
                        if (firstSets[nt].insert(sym).second)
                            changed = true;
                        allDeriveEpsilon = false;
                        break;
                    }

                    if (grammar.isNonTerminal(sym)) {
                        // Add FIRST(sym) - {epsilon} to FIRST(nt)
                        for (auto& f : firstSets[sym]) {
                            if (f != "epsilon") {
                                if (firstSets[nt].insert(f).second)
                                    changed = true;
                            }
                        }
                        // If sym cannot derive epsilon, stop
                        if (firstSets[sym].find("epsilon") == firstSets[sym].end()) {
                            allDeriveEpsilon = false;
                            break;
                        }
                        // sym can derive epsilon, continue to next symbol
                    }
                }

                // If all symbols in the alternative can derive epsilon
                if (allDeriveEpsilon) {
                    if (firstSets[nt].insert("epsilon").second)
                        changed = true;
                }
            }
        }
    }
}

// ============================================================
// Get FIRST of a sequence of symbols (e.g., for a production RHS)
// ============================================================
std::set<std::string> FirstFollow::firstOfSequence(
    const std::vector<std::string>& symbols, Grammar& grammar) {

    std::set<std::string> result;

    if (symbols.empty() || (symbols.size() == 1 && symbols[0] == "epsilon")) {
        result.insert("epsilon");
        return result;
    }

    bool allDeriveEpsilon = true;
    for (size_t i = 0; i < symbols.size(); i++) {
        const std::string& sym = symbols[i];

        if (sym == "epsilon") continue;

        if (grammar.isTerminal(sym) || sym == "$") {
            result.insert(sym);
            allDeriveEpsilon = false;
            break;
        }

        if (grammar.isNonTerminal(sym)) {
            for (auto& f : firstSets[sym]) {
                if (f != "epsilon") {
                    result.insert(f);
                }
            }
            if (firstSets[sym].find("epsilon") == firstSets[sym].end()) {
                allDeriveEpsilon = false;
                break;
            }
        }
    }

    if (allDeriveEpsilon) {
        result.insert("epsilon");
    }

    return result;
}

// ============================================================
// Compute FOLLOW sets for all non-terminals
// Uses fixed-point iteration.
// ============================================================
void FirstFollow::computeFollow(Grammar& grammar) {
    // Initialize empty FOLLOW sets
    for (auto& nt : grammar.nonTerminals) {
        followSets[nt] = {};
    }

    // Rule 1: Place $ in FOLLOW(start symbol)
    followSets[grammar.startSymbol].insert("$");

    bool changed = true;
    while (changed) {
        changed = false;
        for (auto& nt : grammar.nonTerminals) {
            Production& prod = grammar.productions[nt];
            for (auto& alt : prod.rhs) {
                for (size_t i = 0; i < alt.size(); i++) {
                    std::string B = alt[i];
                    if (!grammar.isNonTerminal(B)) continue;

                    // Build β = everything after B in this alternative
                    std::vector<std::string> beta(alt.begin() + i + 1, alt.end());

                    // Rule 2: Add FIRST(β) - {epsilon} to FOLLOW(B)
                    std::set<std::string> firstBeta = firstOfSequence(beta, grammar);
                    for (auto& f : firstBeta) {
                        if (f != "epsilon") {
                            if (followSets[B].insert(f).second)
                                changed = true;
                        }
                    }

                    // Rule 3: If β derives epsilon (or β is empty),
                    //          add FOLLOW(A) to FOLLOW(B)
                    if (firstBeta.find("epsilon") != firstBeta.end()) {
                        for (auto& f : followSets[nt]) {
                            if (followSets[B].insert(f).second)
                                changed = true;
                        }
                    }
                }
            }
        }
    }
}

// ============================================================
// Display FIRST sets in a nice table
// ============================================================
void FirstFollow::displayFirst() const {
    std::cout << std::endl;
    std::cout << "+----------------------+----------------------------------------+" << std::endl;
    std::cout << "| Non-Terminal          | FIRST Set                              |" << std::endl;
    std::cout << "+----------------------+----------------------------------------+" << std::endl;

    for (auto& pair : firstSets) {
        std::string setStr = "{ ";
        bool first = true;
        for (auto& s : pair.second) {
            if (!first) setStr += ", ";
            setStr += s;
            first = false;
        }
        setStr += " }";

        std::cout << "| " << std::left << std::setw(20) << pair.first
                  << " | " << std::left << std::setw(38) << setStr << " |" << std::endl;
    }
    std::cout << "+----------------------+----------------------------------------+" << std::endl;
}

// ============================================================
// Display FOLLOW sets in a nice table
// ============================================================
void FirstFollow::displayFollow() const {
    std::cout << std::endl;
    std::cout << "+----------------------+----------------------------------------+" << std::endl;
    std::cout << "| Non-Terminal          | FOLLOW Set                             |" << std::endl;
    std::cout << "+----------------------+----------------------------------------+" << std::endl;

    for (auto& pair : followSets) {
        std::string setStr = "{ ";
        bool first = true;
        for (auto& s : pair.second) {
            if (!first) setStr += ", ";
            setStr += s;
            first = false;
        }
        setStr += " }";

        std::cout << "| " << std::left << std::setw(20) << pair.first
                  << " | " << std::left << std::setw(38) << setStr << " |" << std::endl;
    }
    std::cout << "+----------------------+----------------------------------------+" << std::endl;
}
