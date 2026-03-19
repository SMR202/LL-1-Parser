#ifndef ERROR_HANDLER_H
#define ERROR_HANDLER_H

#include <string>
#include <vector>
#include <set>

// Stores information about a single parsing error.
struct ParseError {
    int position;           // position in the input token list
    std::string expected;   // what was expected
    std::string found;      // what was actually found
    std::string message;    // human-readable error message
    std::string recovery;   // what recovery action was taken
};

class ErrorHandler {
public:
    std::vector<ParseError> errors;
    int errorCount;

    ErrorHandler() : errorCount(0) {}

    // Report an error: empty table entry (non-terminal on stack, no production for input)
    void reportEmptyEntry(const std::string& nonTerminal,
                          const std::string& inputSymbol,
                          int position,
                          const std::set<std::string>& expected);

    // Report an error: terminal mismatch (terminal on stack doesn't match input)
    void reportMismatch(const std::string& expected,
                        const std::string& found,
                        int position);

    // Report premature end of input
    void reportPrematureEnd(const std::string& expected, int position);

    // Display all errors
    void displayErrors() const;

    // Check if there were any errors
    bool hasErrors() const;

    // Get a summary string
    std::string summary() const;
};

#endif
