#include "parser.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>

// ============================================================
// Format a production as a readable string
// ============================================================
std::string Parser::productionToString(const std::string& lhs,
                                        const std::vector<std::string>& rhs) {
    std::string result = lhs + " -> ";
    for (size_t i = 0; i < rhs.size(); i++) {
        if (i > 0) result += " ";
        result += rhs[i];
    }
    return result;
}

// ============================================================
// Build the LL(1) Parsing Table
//
// For each production A -> α:
//   1. For each terminal 'a' in FIRST(α), set M[A][a] = A -> α
//   2. If epsilon ∈ FIRST(α), for each terminal 'b' in FOLLOW(A),
//      set M[A][b] = A -> α.  If $ ∈ FOLLOW(A), set M[A][$] too.
// ============================================================
void Parser::buildTable(Grammar& grammar, FirstFollow& ff) {
    isLL1 = true;

    for (auto& nt : grammar.nonTerminals) {
        Production& prod = grammar.productions[nt];

        for (auto& alt : prod.rhs) {
            // Get FIRST of this alternative
            std::set<std::string> firstAlpha = ff.firstOfSequence(alt, grammar);

            // Rule 1: for each terminal in FIRST(α)
            for (auto& a : firstAlpha) {
                if (a == "epsilon") continue;  // handle separately below

                if (!table[nt][a].isEmpty) {
                    // Conflict! Not LL(1)
                    std::cerr << "WARNING: LL(1) conflict at M[" << nt << ", " << a
                              << "]: already has "
                              << productionToString(table[nt][a].lhs, table[nt][a].rhs)
                              << ", trying to add "
                              << productionToString(nt, alt) << std::endl;
                    isLL1 = false;
                } else {
                    table[nt][a] = TableEntry(nt, alt);
                }
            }

            // Rule 2: if epsilon is in FIRST(α), use FOLLOW(A)
            if (firstAlpha.find("epsilon") != firstAlpha.end()) {
                for (auto& b : ff.followSets[nt]) {
                    if (!table[nt][b].isEmpty) {
                        std::cerr << "WARNING: LL(1) conflict at M[" << nt << ", " << b
                                  << "]: already has "
                                  << productionToString(table[nt][b].lhs, table[nt][b].rhs)
                                  << ", trying to add "
                                  << productionToString(nt, alt) << std::endl;
                        isLL1 = false;
                    } else {
                        table[nt][b] = TableEntry(nt, alt);
                    }
                }
            }
        }
    }
}

// ============================================================
// Display the LL(1) parsing table
// ============================================================
void Parser::displayTable(Grammar& grammar) const {
    // Collect all terminals + $
    std::vector<std::string> cols;
    for (auto& t : grammar.terminals) {
        cols.push_back(t);
    }
    cols.push_back("$");

    // Column width
    int colWidth = 22;

    // Header
    std::cout << std::endl;
    std::cout << std::left << std::setw(16) << " ";
    for (auto& c : cols) {
        std::cout << "| " << std::left << std::setw(colWidth) << c;
    }
    std::cout << "|" << std::endl;

    // Separator
    std::string sep(16, '-');
    for (size_t i = 0; i < cols.size(); i++) {
        sep += "+" + std::string(colWidth + 1, '-');
    }
    sep += "+";
    std::cout << sep << std::endl;

    // Rows
    for (auto& nt : grammar.nonTerminals) {
        std::cout << std::left << std::setw(16) << nt;
        for (auto& c : cols) {
            std::string cell = "";
            auto ntIt = table.find(nt);
            if (ntIt != table.end()) {
                auto cellIt = ntIt->second.find(c);
                if (cellIt != ntIt->second.end() && !cellIt->second.isEmpty) {
                    cell = productionToString(cellIt->second.lhs, cellIt->second.rhs);
                }
            }
            std::cout << "| " << std::left << std::setw(colWidth) << cell;
        }
        std::cout << "|" << std::endl;
    }
    std::cout << sep << std::endl;

    if (isLL1) {
        std::cout << "\nThe grammar IS LL(1)." << std::endl;
    } else {
        std::cout << "\nThe grammar is NOT LL(1) (conflicts detected)." << std::endl;
    }
}

// ============================================================
// Helper: tokenize an input line into a list of tokens
// ============================================================
static std::vector<std::string> tokenizeInput(const std::string& line) {
    std::vector<std::string> tokens;
    std::istringstream iss(line);
    std::string tok;
    while (iss >> tok) {
        tokens.push_back(tok);
    }
    return tokens;
}

// ============================================================
// Parse a single input string using the LL(1) parsing table
//
// Algorithm:
// 1. Push $ then start symbol onto stack
// 2. Loop:
//    - X = top of stack, a = current input
//    - If X == a == $: ACCEPT
//    - If X == a (terminal match): pop, advance input
//    - If X is non-terminal: look up M[X, a], push RHS in reverse
//    - Otherwise: ERROR
// ============================================================
ParseTree* Parser::parse(const std::string& inputLine, Grammar& grammar,
                          ErrorHandler& errHandler, std::string& traceOutput) {
    std::vector<std::string> input = tokenizeInput(inputLine);
    input.push_back("$");  // append end marker

    Stack parseStack;
    parseStack.push("$");
    parseStack.push(grammar.startSymbol);

    // Create parse tree root
    ParseTree* tree = new ParseTree();
    tree->root = new TreeNode(grammar.startSymbol);

    // We need to track which tree nodes correspond to stack entries.
    // We use a parallel stack of tree node pointers.
    std::vector<TreeNode*> nodeStack;
    nodeStack.push_back(nullptr);  // for $
    nodeStack.push_back(tree->root);

    int pos = 0;       // current position in input
    int step = 0;

    std::ostringstream trace;

    // Table header for trace
    trace << std::left
          << std::setw(6) << "Step"
          << std::setw(36) << "Stack"
          << std::setw(24) << "Input"
          << "Action" << std::endl;
    trace << std::string(90, '-') << std::endl;

    int maxSteps = (int)(input.size() + grammar.nonTerminals.size()) * 100;

    while (step < maxSteps) {
        step++;

        std::string X = parseStack.top();
        std::string a = (pos < (int)input.size()) ? input[pos] : "$";

        // Build remaining input string for display
        std::string remaining;
        for (int i = pos; i < (int)input.size(); i++) {
            if (i > pos) remaining += " ";
            remaining += input[i];
        }

        // Case 1: X == a == $ => Accept
        if (X == "$" && a == "$") {
            trace << std::left
                  << std::setw(6) << step
                  << std::setw(36) << parseStack.display()
                  << std::setw(24) << remaining
                  << "Accept" << std::endl;
            break;
        }

        // Case 2: X == a (terminal match)
        if (X == a) {
            trace << std::left
                  << std::setw(6) << step
                  << std::setw(36) << parseStack.display()
                  << std::setw(24) << remaining
                  << "Match " << a << std::endl;
            parseStack.pop();
            nodeStack.pop_back();
            pos++;
            continue;
        }

        // Case 3: X is a non-terminal
        if (grammar.isNonTerminal(X)) {
            auto ntIt = table.find(X);
            bool hasEntry = false;
            if (ntIt != table.end()) {
                auto cellIt = ntIt->second.find(a);
                if (cellIt != ntIt->second.end() && !cellIt->second.isEmpty) {
                    hasEntry = true;
                    TableEntry& entry = cellIt->second;

                    std::string action = productionToString(entry.lhs, entry.rhs);
                    trace << std::left
                          << std::setw(6) << step
                          << std::setw(36) << parseStack.display()
                          << std::setw(24) << remaining
                          << action << std::endl;

                    TreeNode* currentNode = nodeStack.back();
                    parseStack.pop();
                    nodeStack.pop_back();

                    // Push RHS in reverse order (so first symbol is on top)
                    if (!(entry.rhs.size() == 1 && entry.rhs[0] == "epsilon")) {
                        for (int i = (int)entry.rhs.size() - 1; i >= 0; i--) {
                            parseStack.push(entry.rhs[i]);
                            TreeNode* child = new TreeNode(entry.rhs[i]);
                            if (currentNode) {
                                currentNode->children.push_back(child);
                            }
                            nodeStack.push_back(child);
                        }
                        // Reverse the children order since we added them backwards
                        // Actually we pushed in reverse onto stack, but added to children in reverse too
                        // Let me fix: add children in forward order
                        if (currentNode && !entry.rhs.empty()) {
                            // We added children in reverse order. Fix it.
                            // Actually let's rebuild: clear and re-add properly
                            // The children were added in reverse order. Reverse them.
                            std::reverse(currentNode->children.end() - entry.rhs.size(),
                                         currentNode->children.end());
                        }
                    } else {
                        // epsilon production: add an epsilon leaf
                        if (currentNode) {
                            TreeNode* epsilonNode = new TreeNode("epsilon");
                            currentNode->children.push_back(epsilonNode);
                        }
                    }
                    continue;
                }
            }

            if (!hasEntry) {
                // ERROR: empty table entry
                // Collect expected terminals for this non-terminal
                std::set<std::string> expected;
                if (ntIt != table.end()) {
                    for (auto& cell : ntIt->second) {
                        if (!cell.second.isEmpty) {
                            expected.insert(cell.first);
                        }
                    }
                }

                trace << std::left
                      << std::setw(6) << step
                      << std::setw(36) << parseStack.display()
                      << std::setw(24) << remaining
                      << "ERROR: Unexpected '" << a << "'" << std::endl;

                // Build expected string for trace
                std::string expStr;
                bool first = true;
                for (auto& e : expected) {
                    if (!first) expStr += " or ";
                    expStr += e;
                    first = false;
                }
                if (!expStr.empty()) {
                    trace << std::string(66, ' ') << "Expected: " << expStr << std::endl;
                }

                errHandler.reportEmptyEntry(X, a, pos + 1, expected);

                // Panic mode recovery: skip the unexpected input symbol
                trace << std::string(66, ' ') << "Skipping '" << a << "'" << std::endl;
                pos++;

                // If we've consumed all input, break
                if (pos >= (int)input.size()) {
                    break;
                }
                continue;
            }
        }

        // Case 4: X is a terminal but X != a
        if (grammar.isTerminal(X) || X == "$") {
            trace << std::left
                  << std::setw(6) << step
                  << std::setw(36) << parseStack.display()
                  << std::setw(24) << remaining
                  << "ERROR: Expected '" << X << "', found '" << a << "'" << std::endl;

            errHandler.reportMismatch(X, a, pos + 1);

            // Recovery: pop the expected terminal (pretend it was inserted)
            trace << std::string(66, ' ') << "Inserting missing '" << X << "'" << std::endl;
            parseStack.pop();
            nodeStack.pop_back();
            continue;
        }
    }

    traceOutput = trace.str();
    return tree;
}
