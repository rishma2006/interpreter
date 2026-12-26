#include "interpreter.h"
#include "lexer.h"
#include "parser.h"
#include <fstream>
#include <iostream>
#include <sstream>

// Runs a piece of source code: tokenize -> parse -> run every statement.
static bool run(const std::string& source, Interpreter& interpreter,
                bool showTokens, bool showTree) {
    try {
        std::vector<Token> tokens = tokenize(source);
        if (showTokens)
            for (const Token& t : tokens)
                std::cout << t.line << '\t' << static_cast<int>(t.type) << '\t' << t.text << '\n';
        if (tokens.size() == 1) return true;          // empty input

        Parser parser(tokens);
        std::vector<StmtPtr> program = parser.parseProgram();   // nothing runs if this fails
        if (showTree)
            for (const StmtPtr& stmt : program) std::cout << stmt->toString() << '\n';

        interpreter.interpret(std::move(program));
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

    interpreter.echoExpressions = true;   // REPL shows the value of "1 + 2"
    std::string buffer, line;
    int depth = 0;                        // how many "{" are still open
    while (std::cout << (depth > 0 ? "... " : "> ") && std::getline(std::cin, line)) {
        for (char c : line) {
            if (c == '{') ++depth;
            else if (c == '}') --depth;
        }
        buffer += line + "\n";
        if (depth > 0) continue;          // block not finished: keep reading lines
        depth = 0;

        // In the REPL you may leave out the last ";"
        std::size_t last = buffer.find_last_not_of(" \t\r\n");
        if (last != std::string::npos && buffer[last] != ';' && buffer[last] != '}')
            buffer.insert(last + 1, ";");
        run(buffer, interpreter, showTokens, showTree);
        buffer.clear();
    }
}
