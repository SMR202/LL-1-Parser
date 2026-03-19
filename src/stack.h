#ifndef STACK_H
#define STACK_H

#include <string>
#include <vector>

// Custom stack implementation using a vector internally.
// Stores string symbols (terminals, non-terminals, or "$").
class Stack {
private:
    std::vector<std::string> data;

public:
    void push(const std::string& symbol);
    void pop();
    std::string top() const;
    bool isEmpty() const;
    int size() const;

    // Returns stack contents as a string (bottom to top), e.g. "$ Expr Term"
    std::string display() const;
};

#endif
