#include "tree.h"
#include <iostream>

// ============================================================
// TreeNode destructor: recursively delete all children
// ============================================================
TreeNode::~TreeNode() {
    for (auto* child : children) {
        delete child;
    }
}

// ============================================================
// ParseTree destructor
// ============================================================
ParseTree::~ParseTree() {
    delete root;
}

// ============================================================
// Display tree using ASCII art (tree branches)
// ============================================================
void ParseTree::display() const {
    if (!root) {
        std::cout << "(empty tree)" << std::endl;
        return;
    }
    displayHelper(root, 0, true, "");
}

void ParseTree::displayHelper(TreeNode* node, int depth, bool isLast,
                               std::string prefix) const {
    if (!node) return;

    std::cout << prefix;
    if (depth > 0) {
        std::cout << (isLast ? "|--- " : "|--- ");
    }
    std::cout << node->symbol << std::endl;

    std::string childPrefix = prefix;
    if (depth > 0) {
        childPrefix += (isLast ? "    " : "|   ");
    }

    for (size_t i = 0; i < node->children.size(); i++) {
        bool last = (i == node->children.size() - 1);
        displayHelper(node->children[i], depth + 1, last, childPrefix);
    }
}

// ============================================================
// Get the tree as a string (for file output)
// ============================================================
std::string ParseTree::toString() const {
    if (!root) return "(empty tree)\n";
    std::string result;
    toStringHelper(root, 0, true, "", result);
    return result;
}

void ParseTree::toStringHelper(TreeNode* node, int depth, bool isLast,
                                std::string prefix, std::string& result) const {
    if (!node) return;

    result += prefix;
    if (depth > 0) {
        result += (isLast ? "|--- " : "|--- ");
    }
    result += node->symbol + "\n";

    std::string childPrefix = prefix;
    if (depth > 0) {
        childPrefix += (isLast ? "    " : "│   ");
    }

    for (size_t i = 0; i < node->children.size(); i++) {
        bool last = (i == node->children.size() - 1);
        toStringHelper(node->children[i], depth + 1, last, childPrefix, result);
    }
}
