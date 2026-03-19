#ifndef TREE_H
#define TREE_H

#include <string>
#include <vector>

// A node in the parse tree.
// Internal nodes = non-terminals, leaf nodes = terminals.
struct TreeNode {
    std::string symbol;
    std::vector<TreeNode*> children;

    TreeNode(const std::string& sym) : symbol(sym) {}
    ~TreeNode();
};

class ParseTree {
public:
    TreeNode* root;

    ParseTree() : root(nullptr) {}
    ~ParseTree();

    // Display the tree as indented text.
    void display() const;

    // Get tree as a string (for writing to file).
    std::string toString() const;

private:
    void displayHelper(TreeNode* node, int depth, bool isLast,
                       std::string prefix) const;
    void toStringHelper(TreeNode* node, int depth, bool isLast,
                        std::string prefix, std::string& result) const;
};

#endif
