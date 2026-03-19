#include "stack.h"

void Stack::push(const std::string& symbol) {
    data.push_back(symbol);
}

void Stack::pop() {
    if (!data.empty()) {
        data.pop_back();
    }
}

std::string Stack::top() const {
    if (!data.empty()) {
        return data.back();
    }
    return "";
}

bool Stack::isEmpty() const {
    return data.empty();
}

int Stack::size() const {
    return (int)data.size();
}

std::string Stack::display() const {
    std::string result = "";
    for (int i = 0; i < (int)data.size(); i++) {
        if (i > 0) result += " ";
        result += data[i];
    }
    return result;
}
