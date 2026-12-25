#pragma once
#include "ast.h"
#include "environment.h"
#include <string>
#include <vector>

// Runs statements and works out the value of expressions.
class Interpreter {
public:
    void interpret(const std::vector<StmtPtr>& program);   // run a whole program
    Value evaluate(const Expr& expr);
    bool echoExpressions = false;   // REPL: show the value of "1 + 2;"
    // Turns a value into text for printing: 5, 2.5, true, null, hello
    static std::string stringify(const Value& value);

private:
    void execute(const Stmt& stmt);
    Value evalUnary(const Unary& expr);
    Value evalBinary(const Binary& expr);
    static bool isTruthy(const Value& value);
    Environment environment_;
    [[noreturn]] static void fail(const Token& token, const std::string& message);
};
