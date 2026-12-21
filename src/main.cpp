#include "lexer.h"
#include <fstream>
#include <iostream>
#include <sstream>

// For now this only prints tokens. The parser and interpreter will plug in here.
static bool run(const std::string& source) {
    try {
        for (const Token& t : tokenize(source))
            std::cout << t.line << '\t' << static_cast<int>(t.type) << '\t' << t.text << '\n';
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error, " << e.what() << '\n';
        return false;
    }
}

int main(int argc, char** argv) {
    if (argc > 1) {                       // file mode
        std::ifstream file(argv[1]);
        if (!file) {
            std::cerr << "Cannot open " << argv[1] << '\n';
            return 1;
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        return run(buffer.str()) ? 0 : 1;
    }
    std::string line;                     // REPL
    while (std::cout << "> " && std::getline(std::cin, line)) run(line);
}
