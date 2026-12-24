#include "ast.h"
#include "lexer.h"
#include "parser.h"
#include <fstream>
#include <iostream>
#include <sstream>

// Tokenizes and parses the source, then prints the tree.
// With showTokens it also prints every token.
static bool run(const std::string& source, bool showTokens) {
    try {
        std::vector<Token> tokens = tokenize(source);
        if (showTokens)
            for (const Token& t : tokens)
                std::cout << t.line << '\t' << static_cast<int>(t.type) << '\t' << t.text << '\n';
        if (tokens.size() == 1) return true;          // empty input
        Parser parser(tokens);
        std::cout << parser.parse()->toString() << '\n';
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error, " << e.what() << '\n';
        return false;
    }
}

// ---- Day 4: building trees by hand to test the AST classes ----
static Token tok(TokenType type, const std::string& text) { return Token{type, text, 1}; }
static ExprPtr num(double v) { return std::make_unique<Literal>(Value(v)); }
static ExprPtr var(const std::string& n) {
    return std::make_unique<Variable>(tok(TokenType::Identifier, n));
}
static ExprPtr bin(ExprPtr l, Token op, ExprPtr r) {
    return std::make_unique<Binary>(std::move(l), std::move(op), std::move(r));
}
static ExprPtr un(Token op, ExprPtr r) {
    return std::make_unique<Unary>(std::move(op), std::move(r));
}
static ExprPtr group(ExprPtr e) { return std::make_unique<Grouping>(std::move(e)); }

static void astDemo() {
    using T = TokenType;
    // 1 + 2 * 3
    ExprPtr a = bin(num(1), tok(T::Plus, "+"),
                    bin(num(2), tok(T::Star, "*"), num(3)));
    std::cout << "1 + 2 * 3     ->  " << a->toString() << '\n';

    // (1 + 2) * 3
    ExprPtr b = bin(group(bin(num(1), tok(T::Plus, "+"), num(2))),
                    tok(T::Star, "*"), num(3));
    std::cout << "(1 + 2) * 3   ->  " << b->toString() << '\n';

    // -5 + 2
    ExprPtr c = bin(un(tok(T::Minus, "-"), num(5)), tok(T::Plus, "+"), num(2));
    std::cout << "-5 + 2        ->  " << c->toString() << '\n';

    // !(a == b)
    ExprPtr d = un(tok(T::Bang, "!"),
                   group(bin(var("a"), tok(T::EqualEqual, "=="), var("b"))));
    std::cout << "!(a == b)     ->  " << d->toString() << '\n';

    // YOUR TURN: build 2 * (3 + 4) the same way and print it.
}

int main(int argc, char** argv) {
    bool showTokens = false;
    std::string path;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--tokens") showTokens = true;
        else if (arg == "--ast-demo") { astDemo(); return 0; }
        else path = arg;
    }
    if (!path.empty()) {                  // file mode
        std::ifstream file(path);
        if (!file) {
            std::cerr << "Cannot open " << path << '\n';
            return 1;
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        return run(buffer.str(), showTokens) ? 0 : 1;
    }
    std::string line;                     // REPL
    while (std::cout << "> " && std::getline(std::cin, line)) run(line, showTokens);
}
