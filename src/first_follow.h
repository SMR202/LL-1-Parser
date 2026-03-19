#ifndef FIRST_FOLLOW_H
#define FIRST_FOLLOW_H

#include "grammar.h"
#include <map>
#include <set>
#include <string>

class FirstFollow {
public:
    std::map<std::string, std::set<std::string>> firstSets;
    std::map<std::string, std::set<std::string>> followSets;

    // Compute FIRST sets for all non-terminals in the grammar.
    void computeFirst(Grammar& grammar);

    // Compute FOLLOW sets for all non-terminals in the grammar.
    void computeFollow(Grammar& grammar);

    // Get FIRST of a sequence of symbols (used for parsing table construction).
    std::set<std::string> firstOfSequence(
        const std::vector<std::string>& symbols, Grammar& grammar);

    // Display FIRST sets in tabular format.
    void displayFirst() const;

    // Display FOLLOW sets in tabular format.
    void displayFollow() const;
};

#endif
