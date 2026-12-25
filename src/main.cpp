#include "interpreter.h"
#include "lexer.h"
#include "parser.h"
#include <fstream>
#include <iostream>
#include <sstream>

// Runs one piece of source code: tokenize -> parse -> evaluate -> print.
static bool run(const std::string& source, Interpreter& interpreter,
                bool showTokens, bool showTree) {
    try {
        std::vector<Token> tokens = tokenize(source);
        if (showTokens)
            for (const Token& t : tokens)
                std::cout << t.line << '\t' << static_cast<int>(t.type) << '\t' << t.text << '\n';
        if (tokens.size() == 1) return true;          // empty input

        Parser parser(tokens);
        ExprPtr tree = parser.parse();
        if (showTree) std::cout << tree->toString() << '\n';

        Value result = interpreter.evaluate(*tree);
        std::cout << Interpreter::stringify(result) << '\n';
        return true;
    } catch (const RuntimeError& e) {
        std::cerr << "Runtime error, " << e.what() << '\n';
    } catch (const std::exception& e) {
        std::cerr << "Error, " << e.what() << '\n';
    }
    return false;
}

int main(int argc, char** argv) {
    bool showTokens = false, showTree = false;
    std::string path;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--tokens") showTokens = true;       // also print tokens
        else if (arg == "--ast") showTree = true;       // also print the tree
        else path = arg;
    }

    Interpreter interpreter;
    if (!path.empty()) {                  // file mode
        std::ifstream file(path);
        if (!file) {
            std::cerr << "Cannot open " << path << '\n';
            return 1;
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        return run(buffer.str(), interpreter, showTokens, showTree) ? 0 : 1;
    }
    std::string line;                     // REPL
    while (std::cout << "> " && std::getline(std::cin, line))
        run(line, interpreter, showTokens, showTree);
}
