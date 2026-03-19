#include "error_handler.h"
#include <iostream>
#include <sstream>

// ============================================================
// Report error: empty table entry
// This happens when the parser sees a non-terminal on top of the stack
// but has no production for the current input symbol.
// ============================================================
void ErrorHandler::reportEmptyEntry(const std::string& nonTerminal,
                                     const std::string& inputSymbol,
                                     int position,
                                     const std::set<std::string>& expected) {
    ParseError err;
    err.position = position;
    err.found = inputSymbol;

    // Build expected list
    std::string expStr = "";
    bool first = true;
    for (auto& e : expected) {
        if (!first) expStr += ", ";
        expStr += e;
        first = false;
    }
    err.expected = expStr;

    std::ostringstream oss;
    oss << "Error at position " << position << ": Unexpected '" << inputSymbol << "'";
    if (!expStr.empty()) {
        oss << "\n         Expected: " << expStr;
    }
    err.message = oss.str();
    err.recovery = "Skipping '" + inputSymbol + "'";

    errors.push_back(err);
    errorCount++;
}

// ============================================================
// Report error: terminal mismatch
// ============================================================
void ErrorHandler::reportMismatch(const std::string& expected,
                                   const std::string& found,
                                   int position) {
    ParseError err;
    err.position = position;
    err.expected = expected;
    err.found = found;

    std::ostringstream oss;
    oss << "Error at position " << position << ": Expected '" << expected
        << "', found '" << found << "'";
    err.message = oss.str();
    err.recovery = "Inserting missing '" + expected + "'";

    errors.push_back(err);
    errorCount++;
}

// ============================================================
// Report error: premature end of input
// ============================================================
void ErrorHandler::reportPrematureEnd(const std::string& expected, int position) {
    ParseError err;
    err.position = position;
    err.expected = expected;
    err.found = "$";

    std::ostringstream oss;
    oss << "Error at position " << position << ": Premature end of input"
        << "\n         Expected: " << expected;
    err.message = oss.str();
    err.recovery = "Inserting missing '" + expected + "'";

    errors.push_back(err);
    errorCount++;
}

// ============================================================
// Display all collected errors
// ============================================================
void ErrorHandler::displayErrors() const {
    for (size_t i = 0; i < errors.size(); i++) {
        std::cout << "  [Error " << (i + 1) << "] " << errors[i].message << std::endl;
        std::cout << "            Recovery: " << errors[i].recovery << std::endl;
    }
}

// ============================================================
// Check if there were errors
// ============================================================
bool ErrorHandler::hasErrors() const {
    return errorCount > 0;
}

// ============================================================
// Get summary string
// ============================================================
std::string ErrorHandler::summary() const {
    std::ostringstream oss;
    if (errorCount == 0) {
        oss << "String accepted successfully!";
    } else {
        oss << "Parsing completed with " << errorCount << " error(s).";
    }
    return oss.str();
}
