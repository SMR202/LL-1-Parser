#ifndef PARSER_H
#define PARSER_H

#include "grammar.h"
#include "first_follow.h"
#include "stack.h"
#include "tree.h"
#include "error_handler.h"
#include <map>
#include <string>
#include <vector>

// A single entry in the parsing table: stores the production to use.
// production = {lhs, rhs_alternative}
struct TableEntry {
    std::string lhs;
    std::vector<std::string> rhs;  // one specific alternative
    bool isEmpty;

    TableEntry() : isEmpty(true) {}
    TableEntry(const std::string& l, const std::vector<std::string>& r)
        : lhs(l), rhs(r), isEmpty(false) {}
};

class Parser {
public:
    // The parsing table: M[NonTerminal][Terminal] = TableEntry
    std::map<std::string, std::map<std::string, TableEntry>> table;
    bool isLL1;  // true if the grammar is LL(1)

    // Build the LL(1) parsing table.
    void buildTable(Grammar& grammar, FirstFollow& ff);

    // Display the parsing table.
    void displayTable(Grammar& grammar) const;

    // Parse a single input string. Returns the parse tree.
    // traceOutput receives the step-by-step trace as a string.
    ParseTree* parse(const std::string& inputLine, Grammar& grammar,
                     ErrorHandler& errHandler, std::string& traceOutput);

    // Helper: format a production as a string, e.g. "Expr -> Term ExprPrime"
    static std::string productionToString(const std::string& lhs,
                                           const std::vector<std::string>& rhs);
};

#endif
