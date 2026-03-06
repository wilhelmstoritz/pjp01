// interpreter of arithmetic expressions
// supports +, -, *, / (integer division) with standard priorities and parentheses
// only binary operators and positive integers are allowed

#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <stdexcept>

// --- lexer ------------------------------------------------------------------

// token types produced by the lexer
enum class TokenType {
    Number,    // positive integer literal
    Plus,      // '+'
    Minus,     // '-'
    Star,      // '*'
    Slash,     // '/'
    LParen,    // '('
    RParen,    // ')'
    End        // end of input
};

// a single token with its type and optional integer value
struct Token {
    TokenType type;
    int value; // meaningful only for Number tokens

    Token(TokenType type, int value = 0) : type(type), value(value) {}
};

// lexer: converts input string into a sequence of tokens
// skips spaces and tabs, reports errors for unexpected characters
std::vector<Token> tokenize(const std::string& input) {
    std::vector<Token> tokens;
    size_t i = 0;

    while (i < input.size()) {
        char c = input[i];

        // skip whitespace
        if (c == ' ' || c == '\t') {
            i++;
            continue;
        }

        // parse a positive integer literal (one or more digits)
        if (std::isdigit(c)) {
            int value = 0;
            while (i < input.size() && std::isdigit(input[i])) {
                value = value * 10 + (input[i] - '0');
                i++;
            }
            tokens.emplace_back(TokenType::Number, value);
            continue;
        }

        // single-character operators and parentheses
        switch (c) {
            case '+': tokens.emplace_back(TokenType::Plus);   break;
            case '-': tokens.emplace_back(TokenType::Minus);  break;
            case '*': tokens.emplace_back(TokenType::Star);   break;
            case '/': tokens.emplace_back(TokenType::Slash);  break;
            case '(': tokens.emplace_back(TokenType::LParen); break;
            case ')': tokens.emplace_back(TokenType::RParen); break;
            default:
                // unexpected character — signal an error
                throw std::runtime_error("unexpected character");
        }
        i++;
    }

    tokens.emplace_back(TokenType::End);
    return tokens;
}

// --- parser -----------------------------------------------------------------

// recursive descent parser that evaluates the expression during parsing
// grammar:
//   expr   -> term (('+' | '-') term)*
//   term   -> factor (('*' | '/') factor)*
//   factor -> NUMBER | '(' expr ')'

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens)
        : tokens_(tokens), pos_(0) {}

    // parse the full expression and verify nothing is left over
    int parse() {
        int result = parseExpr();
        if (current().type != TokenType::End) {
            throw std::runtime_error("unexpected token after expression");
        }
        return result;
    }

private:
    const std::vector<Token>& tokens_;
    size_t pos_;

    // return the current token without consuming it
    const Token& current() const {
        return tokens_[pos_];
    }

    // consume the current token and advance to the next one
    void advance() {
        pos_++;
    }

    // expect and consume a token of a given type, throw on mismatch
    void expect(TokenType type) {
        if (current().type != type) {
            throw std::runtime_error("unexpected token");
        }
        advance();
    }

    // expr -> term (('+' | '-') term)*
    // handles addition and subtraction with left associativity
    int parseExpr() {
        int result = parseTerm();

        while (current().type == TokenType::Plus ||
               current().type == TokenType::Minus) {
            TokenType op = current().type;
            advance();
            int right = parseTerm();

            if (op == TokenType::Plus) {
                result += right;
            } else {
                result -= right;
            }
        }

        return result;
    }

    // term -> factor (('*' | '/') factor)*
    // handles multiplication and integer division with left associativity
    int parseTerm() {
        int result = parseFactor();

        while (current().type == TokenType::Star ||
               current().type == TokenType::Slash) {
            TokenType op = current().type;
            advance();
            int right = parseFactor();

            if (op == TokenType::Star) {
                result *= right;
            } else {
                // division by zero is an error
                if (right == 0) {
                    throw std::runtime_error("division by zero");
                }
                result /= right;
            }
        }

        return result;
    }

    // factor -> NUMBER | '(' expr ')'
    // handles atoms: integer literals and parenthesized sub-expressions
    int parseFactor() {
        if (current().type == TokenType::Number) {
            int value = current().value;
            advance();
            return value;
        }

        if (current().type == TokenType::LParen) {
            advance();
            int result = parseExpr();
            expect(TokenType::RParen);
            return result;
        }

        // neither a number nor '(' — syntax error
        throw std::runtime_error("expected number or '('");
    }
};

// --- main -------------------------------------------------------------------

int main() {
    int n;
    std::cin >> n;

    // consume the rest of the first line (including newline)
    std::string line;
    std::getline(std::cin, line);

    for (int i = 0; i < n; i++) {
        std::getline(std::cin, line);

        try {
            std::vector<Token> tokens = tokenize(line);
            Parser parser(tokens);
            int result = parser.parse();
            std::cout << result << "\n";
        } catch (const std::runtime_error&) {
            std::cout << "ERROR" << "\n";
        }
    }

    return 0;
}
