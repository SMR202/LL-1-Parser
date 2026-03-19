#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "grammar.h"
#include "first_follow.h"
#include "parser.h"
#include "error_handler.h"
#include "tree.h"

// ============================================================
// Helper: read all non-empty lines from a file
// ============================================================
static std::vector<std::string> readLines(const std::string& filename) {
    std::vector<std::string> lines;
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file: " << filename << std::endl;
        return lines;
    }
    std::string line;
    while (std::getline(file, line)) {
        // Trim
        size_t start = line.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) continue;
        size_t end = line.find_last_not_of(" \t\r\n");
        lines.push_back(line.substr(start, end - start + 1));
    }
    file.close();
    return lines;
}

// ============================================================
// Helper: write a string to a file
// ============================================================
static void writeToFile(const std::string& filename, const std::string& content) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot write to file: " << filename << std::endl;
        return;
    }
    file << content;
    file.close();
}

// ============================================================
// Helper: capture grammar display to a string
// ============================================================
static std::string captureGrammarDisplay(Grammar& grammar) {
    std::ostringstream oss;
    for (auto& nt : grammar.nonTerminals) {
        auto it = grammar.productions.find(nt);
        if (it == grammar.productions.end()) continue;
        const Production& prod = it->second;
        oss << prod.lhs << " -> ";
        for (size_t i = 0; i < prod.rhs.size(); i++) {
            if (i > 0) oss << " | ";
            for (size_t j = 0; j < prod.rhs[i].size(); j++) {
                if (j > 0) oss << " ";
                oss << prod.rhs[i][j];
            }
        }
        oss << std::endl;
    }
    return oss.str();
}

// ============================================================
// Helper: capture FIRST/FOLLOW sets to a string
// ============================================================
static std::string captureFirstFollow(FirstFollow& ff) {
    std::ostringstream oss;

    oss << "FIRST Sets:" << std::endl;
    oss << "+----------------------+----------------------------------------+" << std::endl;
    oss << "| Non-Terminal          | FIRST Set                              |" << std::endl;
    oss << "+----------------------+----------------------------------------+" << std::endl;
    for (auto& pair : ff.firstSets) {
        std::string setStr = "{ ";
        bool first = true;
        for (auto& s : pair.second) {
            if (!first) setStr += ", ";
            setStr += s;
            first = false;
        }
        setStr += " }";
        oss << "| ";
        // Manual padding
        std::string ntPadded = pair.first;
        while (ntPadded.size() < 20) ntPadded += " ";
        std::string setPadded = setStr;
        while (setPadded.size() < 38) setPadded += " ";
        oss << ntPadded << " | " << setPadded << " |" << std::endl;
    }
    oss << "+----------------------+----------------------------------------+" << std::endl;

    oss << std::endl << "FOLLOW Sets:" << std::endl;
    oss << "+----------------------+----------------------------------------+" << std::endl;
    oss << "| Non-Terminal          | FOLLOW Set                             |" << std::endl;
    oss << "+----------------------+----------------------------------------+" << std::endl;
    for (auto& pair : ff.followSets) {
        std::string setStr = "{ ";
        bool first = true;
        for (auto& s : pair.second) {
            if (!first) setStr += ", ";
            setStr += s;
            first = false;
        }
        setStr += " }";
        oss << "| ";
        std::string ntPadded = pair.first;
        while (ntPadded.size() < 20) ntPadded += " ";
        std::string setPadded = setStr;
        while (setPadded.size() < 38) setPadded += " ";
        oss << ntPadded << " | " << setPadded << " |" << std::endl;
    }
    oss << "+----------------------+----------------------------------------+" << std::endl;

    return oss.str();
}

// ============================================================
// MAIN
// Usage: parser <grammar_file> <input_file>
// ============================================================
int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Usage: " << argv[0] << " <grammar_file> <input_file>" << std::endl;
        std::cout << "Example: " << argv[0] << " input/grammar2.txt input/input_valid.txt" << std::endl;
        return 1;
    }

    std::string grammarFile = argv[1];
    std::string inputFile = argv[2];

    // ----------------------------------------------------------
    // Step 1: Read the grammar
    // ----------------------------------------------------------
    Grammar grammar;
    if (!grammar.readFromFile(grammarFile)) {
        return 1;
    }

    std::cout << "========================================" << std::endl;
    std::cout << "  LL(1) Parser - Compiler Construction  " << std::endl;
    std::cout << "========================================" << std::endl;

    std::cout << std::endl << "--- Original Grammar ---" << std::endl;
    grammar.display();

    // Collect all output for files
    std::string transformedOutput;

    // ----------------------------------------------------------
    // Step 2: Left Factoring
    // ----------------------------------------------------------
    grammar.leftFactor();
    std::cout << std::endl << "--- After Left Factoring ---" << std::endl;
    grammar.display();
    transformedOutput += "After Left Factoring:\n" + captureGrammarDisplay(grammar) + "\n";

    // ----------------------------------------------------------
    // Step 3: Left Recursion Removal
    // ----------------------------------------------------------
    grammar.removeLeftRecursion();
    std::cout << std::endl << "--- After Left Recursion Removal ---" << std::endl;
    grammar.display();
    transformedOutput += "After Left Recursion Removal:\n" + captureGrammarDisplay(grammar) + "\n";

    // ----------------------------------------------------------
    // Step 4: Compute FIRST sets
    // ----------------------------------------------------------
    FirstFollow ff;
    ff.computeFirst(grammar);
    std::cout << std::endl << "--- FIRST Sets ---";
    ff.displayFirst();

    // ----------------------------------------------------------
    // Step 5: Compute FOLLOW sets
    // ----------------------------------------------------------
    ff.computeFollow(grammar);
    std::cout << std::endl << "--- FOLLOW Sets ---";
    ff.displayFollow();

    // Save FIRST/FOLLOW to file
    std::string ffOutput = captureFirstFollow(ff);

    // ----------------------------------------------------------
    // Step 6: Build LL(1) Parsing Table
    // ----------------------------------------------------------
    Parser parser;
    parser.buildTable(grammar, ff);
    std::cout << std::endl << "--- LL(1) Parsing Table ---";
    parser.displayTable(grammar);

    if (!parser.isLL1) {
        std::cout << std::endl << "WARNING: Grammar is not LL(1). Parsing may produce incorrect results." << std::endl;
    }

    // ----------------------------------------------------------
    // Step 7: Read input strings and parse each
    // ----------------------------------------------------------
    std::vector<std::string> inputs = readLines(inputFile);
    if (inputs.empty()) {
        std::cout << std::endl << "No input strings to parse." << std::endl;
        // Still write output files
        writeToFile("output/grammar_transformed.txt", transformedOutput);
        writeToFile("output/first_follow_sets.txt", ffOutput);
        return 0;
    }

    std::string allTraces;
    std::string allTrees;

    std::cout << std::endl << "========================================" << std::endl;
    std::cout << "  Parsing Input Strings" << std::endl;
    std::cout << "========================================" << std::endl;

    for (size_t i = 0; i < inputs.size(); i++) {
        std::cout << std::endl << "--- Parsing: \"" << inputs[i] << "\" ---" << std::endl;

        ErrorHandler errHandler;
        std::string trace;
        ParseTree* tree = parser.parse(inputs[i], grammar, errHandler, trace);

        // Display trace
        std::cout << trace << std::endl;

        // Display result
        std::cout << "Result: " << errHandler.summary() << std::endl;

        if (errHandler.hasErrors()) {
            std::cout << std::endl << "Errors:" << std::endl;
            errHandler.displayErrors();
        }

        // Display parse tree
        if (tree && tree->root) {
            std::cout << std::endl << "Parse Tree:" << std::endl;
            tree->display();
        }

        // Collect for output files
        allTraces += "Input: \"" + inputs[i] + "\"\n";
        allTraces += trace + "\n";
        allTraces += "Result: " + errHandler.summary() + "\n\n";

        if (tree && tree->root) {
            allTrees += "Input: \"" + inputs[i] + "\"\n";
            allTrees += tree->toString() + "\n";
        }

        delete tree;
    }

    // ----------------------------------------------------------
    // Write output files
    // ----------------------------------------------------------
    writeToFile("output/grammar_transformed.txt", transformedOutput);
    writeToFile("output/first_follow_sets.txt", ffOutput);
    writeToFile("output/parsing_trace1.txt", allTraces);
    writeToFile("output/parse_trees.txt", allTrees);

    std::cout << std::endl << "========================================" << std::endl;
    std::cout << "  Output files written to output/" << std::endl;
    std::cout << "========================================" << std::endl;

    return 0;
}
