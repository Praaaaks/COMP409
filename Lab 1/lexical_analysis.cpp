#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <unordered_set>
#include <iomanip>

enum class TokenType {
    KEYWORD, IDENTIFIER, FUNCTION_CALL, OPERATOR, INTEGER, FLOAT, STRING, DELIMITER, COMMENT, UNKNOWN
};

static const char* typeName(TokenType t) {
    switch(t) {
        case TokenType::KEYWORD:       return "KEYWORD";
        case TokenType::IDENTIFIER:    return "IDENTIFIER";
        case TokenType::FUNCTION_CALL: return "FUNCTION_CALL";
        case TokenType::OPERATOR:      return "OPERATOR";
        case TokenType::INTEGER:       return "INTEGER";
        case TokenType::FLOAT:         return "FLOAT";
        case TokenType::STRING:        return "STRING";
        case TokenType::DELIMITER:     return "DELIMITER";
        case TokenType::COMMENT:       return "COMMENT";
        default:                       return "UNKNOWN";
    }
}


struct Token {
    TokenType type;
    std::string value;
    int line;
};

class Lexer {
    public:
        Lexer() : keywords_({
        "int","float","double","char","void","bool",
        "if","else","while","for","do","return",
        "switch","case","break","continue","struct",
        "typedef","enum","const","class",
        "public","private","protected","static"
    }) {}

    std::vector<Token> tokenize(const std::string& src) {
        src_  = src;
        pos_  = 0;
        line_ = 1;
        tokens_.clear();

        while (!atEnd()) {
            skipWhitespace();
            if (atEnd()) break;

            char c = peek();

            if (c == '/' && peekNext() == '/')      readLineComment();
            else if (c == '/' && peekNext() == '*') readBlockComment();
            else if (c == '"' || c == '\'')         readString(c);
            else if (std::isalpha(c) || c == '_')   readIdentOrKeyword();
            else if (std::isdigit(c))               readNumber();
            else if (isOperatorChar(c))             readOperator();
            else if (isDelimiter(c))              readDelimiter();
            else {
                /* Unknown single character */
                tokens_.push_back({TokenType::UNKNOWN, std::string(1, advance()), line_});
            }
        }
        return tokens_;
    }

    void printTokens(const std::vector<Token>& tokens) {
        std::cout << std::left
                  << std::setw(18) << "TYPE"
                  << std::setw(30) << "VALUE"
                  << "LINE\n";
        std::cout << std::string(55, '-') << '\n';
        for (auto& tok : tokens)
            std::cout << std::left
                      << std::setw(18) << typeName(tok.type)
                      << std::setw(30) << tok.value
                      << tok.line << '\n';
    }

    private:
        std::string src_;
        size_t      pos_;
        int         line_;
        std::vector<Token> tokens_;
        std::unordered_set<std::string> keywords_;

        bool   atEnd()              const { return pos_ >= src_.size(); }
        char   peek()               const { return atEnd() ? '\0' : src_[pos_]; }
        char   peekNext()           const { return (pos_+1 >= src_.size()) ? '\0' : src_[pos_+1]; }
        char   advance()                  { return src_[pos_++]; }

        // Character classifiers
        bool isOperatorChar(char c) const { return std::string("+-*/%=<>!&|^~").find(c) != std::string::npos; }
        bool isDelimiter(char c)  const { return std::string("(){}[];,.:").find(c) != std::string::npos; }

        // Skip whitespace, track line numbers
        void skipWhitespace() {
            while (!atEnd() && std::isspace((unsigned char)peek())) {
                if (advance() == '\n') line_++;
            }
        }

        // Comments
        void readLineComment() {
            std::string val;
            while (!atEnd() && peek() != '\n')
                val += advance();
            tokens_.push_back({TokenType::COMMENT, val, line_});
        }

        void readBlockComment() {
            std::string val;
            int startLine = line_;
            val += advance(); val += advance();  // consume '/' '*'
            while (!atEnd()) {
                if (peek() == '*' && peekNext() == '/') {
                    val += advance(); val += advance();  // consume '*' '/'
                    break;
                }
                if (peek() == '\n') line_++;
                val += advance();
            }
            tokens_.push_back({TokenType::COMMENT, val, startLine});
        }

        // "string" or 'char' literal 
        void readString(char quote) {
            std::string val;
            val += advance();  // opening quote
            while (!atEnd() && peek() != quote) {
                if (peek() == '\\') val += advance();  // escape char
                val += advance();
            }
            if (!atEnd()) val += advance();  // closing quote
            tokens_.push_back({TokenType::STRING, val, line_});
        }

        // Identifier, keyword, or function call
        void readIdentOrKeyword() {
            std::string val;
            while (!atEnd() && (std::isalnum((unsigned char)peek()) || peek() == '_'))
                val += advance();

            /* Peek past spaces to see if '(' follows → function call */
            size_t lookahead = pos_;
            while (lookahead < src_.size() && src_[lookahead] == ' ') lookahead++;
            bool isCall = (lookahead < src_.size() && src_[lookahead] == '(');

            TokenType type;
            if      (isCall)               type = TokenType::FUNCTION_CALL;
            else if (keywords_.count(val)) type = TokenType::KEYWORD;
            else                           type = TokenType::IDENTIFIER;

            tokens_.push_back({type, val, line_});
        }

        // Integer or float literal 
        void readNumber() {
            std::string val;
            bool isFloat = false;

            while (!atEnd() && std::isdigit((unsigned char)peek()))
                val += advance();

            /* Decimal point followed by more digits → float */
            if (!atEnd() && peek() == '.' && std::isdigit((unsigned char)peekNext())) {
                isFloat = true;
                val += advance();  // '.'
                while (!atEnd() && std::isdigit((unsigned char)peek()))
                    val += advance();
            }

            tokens_.push_back({isFloat ? TokenType::FLOAT : TokenType::INTEGER, val, line_});
        }

        // Operators
        void readOperator() {
            char  c    = advance();
            char  next = peek();
            std::string val(1, c);

            // Two-character operator
            bool twoChar = false;
            if (next != '\0') {
                std::string two = {c, next};
                static const char* twoCharOps[] = {
                    "==","!=","<=",">=","&&","||","++","--","+=","-=","*=","/=","->", nullptr
                };
                for (int i = 0; twoCharOps[i]; i++) {
                    if (two == twoCharOps[i]) { twoChar = true; break; }
                }
            }

            if (twoChar) { val += advance(); }   // consume second char

            tokens_.push_back({TokenType::OPERATOR, val, line_});
        }

        // Delimiter
        void readDelimiter() {
            tokens_.push_back({TokenType::DELIMITER, std::string(1, advance()), line_});
        }
};

int main(int argc, char* argv[]){
    if (argc < 2) { std::cerr << "Usage: " << argv[0] << " <file>\n"; return 1; }

    std::ifstream file(argv[1]);
    if (!file) { std::cerr << "Cannot open: " << argv[1] << '\n'; return 1; }

    std::string source((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());

    Lexer lexer;
    auto  tokens = lexer.tokenize(source);

    lexer.printTokens(tokens);
    std::cout << "\nTotal tokens: " << tokens.size() << '\n';
    return 0;
}