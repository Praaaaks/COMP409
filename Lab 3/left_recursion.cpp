#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>

static std::string trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t");
    return str.substr(start, end - start + 1);
}

static std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delimiter)) {
        tokens.push_back(trim(token));
    }
    return tokens;
}

struct Production {
    std::string lhs;
    std::vector<std::string> alternatives;
};

static Production parseLine(const std::string& line) {
    Production prod;
    size_t arrowPos = line.find("->");
    prod.lhs = trim(line.substr(0, arrowPos));
    std::string rhs = trim(line.substr(arrowPos + 2));
    prod.alternatives = split(rhs, '|');
    return prod;
}

static std::vector<Production> removeLeftRecursion(const Production& prod) {
    std::vector<std::string> recursive, nonRecursive;
    
    for (auto& alt : prod.alternatives) {
        if(alt.size() >= prod.lhs.size() && alt.substr(0, prod.lhs.size()) == prod.lhs
            && (alt.size() == prod.lhs.size() || alt[prod.lhs.size()] == ' ')) {
            std::string alpha = trim(alt.substr(prod.lhs.size()));
            recursive.push_back(alpha);
        } else {
            nonRecursive.push_back(alt);
        }
    }

    if (recursive.empty()) {
        return {prod};
    }

    std::string prime = prod.lhs + "'";

    Production newProd;
    newProd.lhs = prime;

    for (auto& beta : nonRecursive) {
        if (beta == "e" || beta.empty())
            newProd.alternatives.push_back(prime);
        else
            newProd.alternatives.push_back(beta + " " + prime);
    }

    if (newProd.alternatives.empty())
        newProd.alternatives.push_back(prime);

    Production primeProd;
    primeProd.lhs = prime;
    for(auto& alpha : recursive) {
        if (alpha.empty())
            primeProd.alternatives.push_back(prime);
        else
            primeProd.alternatives.push_back(alpha + " " + prime);
    }

    return {newProd, primeProd};
}

static void printGrammar(const std::vector<Production>& grammar){
    for (auto& prod : grammar) {
        std::cout << prod.lhs << " -> ";
        for (size_t i = 0; i < prod.alternatives.size(); i++) {
            std::cout << prod.alternatives[i];
            if (i < prod.alternatives.size() - 1) std::cout << " | ";
        }
        std::cout << std::endl;
    }
}

int main() {
    std::cout<<"Enter grammar productions (one per line, empty line to finish):\n";
    std::cout<<"Format: A -> A a | b | c\n";
    std::cout<<"For epsilon, use 'e'\n";

    std::vector<Production> grammar;
    std::string line;

    while(std::getline(std::cin, line)) {
        line = trim(line);
        if (line.empty()) break;
        if (line.find("->") == std::string::npos) {
            std::cout << " [ skipped invalid line : \"" << line << "\" ]\n" << std::endl;
            continue;
        }
        grammar.push_back(parseLine(line));
    }

    if (grammar.empty()) {
        std::cout << "No valid productions entered. Exiting." << std::endl;
        return 0;
    }

    std::cout << "\nOriginal Grammar:\n";
    printGrammar(grammar);

    std::vector<Production> result;
    bool anyRemoved = false;

    for (auto& prod : grammar) {
        auto newProds = removeLeftRecursion(prod);
        if (newProds.size() > 1) anyRemoved = true;
        for (auto& newProd : newProds) {
            result.push_back(newProd);
        }
    }

    if (anyRemoved) {
        std::cout << "\nGrammar after removing left recursion:\n";
        printGrammar(result);
    } else {
        std::cout << "\nNo left recursion detected in the grammar.\n";
    }

    return 0;
}