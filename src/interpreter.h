#pragma once
#include "ast.h"
#include "environment.h"
#include <memory>
#include <string>
#include <vector>

// Used to jump out of / skip a round of a loop. Caught by the loop in execute().
struct BreakSignal {};
struct ContinueSignal {};
// Used by "return". Carries the value back to the function call.
struct ReturnSignal { Value value; };

// Runs statements and works out the value of expressions.
class Interpreter {
public:
    void interpret(std::vector<StmtPtr> program);   // run a whole program
    // Runs statements inside `env`, then goes back to the old scope.
    void executeBlock(const std::vector<StmtPtr>& statements, std::shared_ptr<Environment> env);
    Value evaluate(const Expr& expr);
    bool echoExpressions = false;   // REPL: show the value of "1 + 2;"
    // Turns a value into text for printing: 5, 2.5, true, null, hello
    static std::string stringify(const Value& value);

private:
    void execute(const Stmt& stmt);
    Value evalCall(const Call& expr);
    Value evalUnary(const Unary& expr);
    Value evalBinary(const Binary& expr);
    static bool isTruthy(const Value& value);
    // Programs are kept alive here because functions point into their trees.
    std::vector<std::vector<StmtPtr>> programs_;
    int callDepth_ = 0;                  // how many calls are running right now
    static constexpr int kMaxCallDepth = 400;
    std::shared_ptr<Environment> environment_ = std::make_shared<Environment>();  // current scope
    [[noreturn]] static void fail(const Token& token, const std::string& message);
};
