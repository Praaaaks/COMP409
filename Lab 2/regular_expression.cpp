#include <iostream>
#include <string>

class Regex {
    public:
        Regex(const std::string& pattern) : pattern_(pattern) {}

        bool matches(const std::string& text) const {
            return matchHere(pattern_.c_str(), text.c_str());
        }
    
        private:
            std::string pattern_;

            static bool matchSingle(char p, char t) {
                return p == '.' || p == t;
            }

            static size_t endOf(const std::string& p, size_t pos) {
                if (p[pos] == '(') {
                    int depth = 1;
                    pos++;
                    while (pos < p.size() && depth > 0) {
                        if (p[pos] == '(') depth++;
                        else if (p[pos] == ')') depth--;
                        pos++;
                    }
                    return pos;
                }
                return pos + 1;
            }

            static int matchAtom(const std::string& p, size_t pPos, const std::string& s, size_t sPos) {
                if (pPos >= p.size()) return -1;
                
                if (p[pPos] == '(') {
                    size_t end = endOf(p, pPos);
                    std::string inner = p.substr(pPos + 1, end - pPos - 2);

                    for (size_t len = 0; len <= s.size() - sPos; len++) {
                        std::string chunk = s.substr(sPos, len);
                        if (matchHere(inner, chunk)) {
                            return end;
                        }
                    }
                    return -1;
                }

                if (sPos < s.size() && matchSingle(p[pPos], s[sPos])) {
                    return 1;
                }
                return -1;
            }
            
            static bool matchHere(const std::string& p, const std::string& s) {
                if (p.empty()) return s.empty();

                {
                    int depth = 0;
                    for (size_t i = 0; i < p.size(); i++) {
                        if  (p[i] == '(') depth++;
                        else if (p[i] == ')') depth--;
                        else if (p[i] == '|' && depth == 0) {
                            return matchHere(p.substr(0, i), s) || matchHere(p.substr(i + 1), s);
                        }
                    }
                }

                size_t end = endOf(p, 0);
                char next = (end < p.size()) ? p[end] : '\0';

                if (next == '*') {
                    std::string rest = p.substr(end + 1);

                    if (matchHere(rest, s)) return true;

                    size_t sPos = 0;
                    while (sPos < s.size()) {
                        int consumed = matchAtom(p, 0, s, sPos);
                        if (consumed < 0) break;
                        sPos += consumed;
                        if (matchHere(rest, s.substr(sPos))) return true;
                    }
                    return false;
                }

                if (next == '+') {
                    std::string rest = p.substr(end + 1);
                    int consumed = matchAtom(p, 0, s, 0);
                    if (consumed < 0) return false;

                    size_t sPos = consumed;
                    if (matchHere(rest, s.substr(sPos))) return true;
                    
                    while (sPos < s.size()) {
                        consumed = matchAtom(p, 0, s, sPos);
                        if (consumed < 0) break;
                        sPos += consumed;
                        if (matchHere(rest, s.substr(sPos))) return true;
                    }
                    return false;
                }

                if (next == '?') {
                    std::string rest = p.substr(end + 1);
                    int consumed = matchAtom(p, 0, s, 0);
                    if (consumed >= 0 && matchHere(rest, s.substr(consumed))) return true;
                    return matchHere(rest, s);
                }

                {
                    int consumed = matchAtom(p, 0, s, 0);
                    if (consumed < 0) return false;
                    return matchHere(p.substr(end), s.substr(consumed));
                }
            }
};

int main() {
    std::string regex, input;

    std::cout << "Enter regex pattern: ";
    std::cin >> regex;
    std::cout << "Enter input string: ";
    std::cin >> input;

    Regex re(regex);
    bool result = re.matches(input);

    std::cout << "\n Regular Expression: \"" << regex << "\"\n";
    std::cout << " Input String: \"" << input << "\"\n";
    std::cout << " Result: " << (result ? "Valid" : "Invalid") << "\n";

    return 0;
}