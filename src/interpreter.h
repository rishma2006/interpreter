#pragma once
#include "ast.h"
#include <stdexcept>
#include <string>

// Thrown when a program breaks a rule while running (e.g. "hi" - 5).
struct RuntimeError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Walks the expression tree and works out its value.
class Interpreter {
public:
    Value evaluate(const Expr& expr);
    // Turns a value into text for printing: 5, 2.5, true, null, hello
    static std::string stringify(const Value& value);

private:
    Value evalUnary(const Unary& expr);
    Value evalBinary(const Binary& expr);
    static bool isTruthy(const Value& value);
    [[noreturn]] static void fail(const Token& token, const std::string& message);
};
