#pragma once
#include "ast.h"
#include "environment.h"
#include <memory>
#include <string>
#include <vector>

class Interpreter;

// Anything you can put "(...)" after.
struct Callable {
    virtual ~Callable() = default;
    virtual std::size_t arity() const = 0;   // how many arguments it needs
    virtual Value call(Interpreter& interpreter, const std::vector<Value>& arguments) = 0;
    virtual std::string toString() const = 0;
};

// A function written in our language with "fun".
class Function : public Callable {
public:
    // "closure" is the scope where the function was DEFINED. It is remembered,
    // so the function can still use those variables later (this is a closure).
    Function(const FunctionStmt& declaration, std::shared_ptr<Environment> closure)
        : declaration_(declaration), closure_(std::move(closure)) {}

    std::size_t arity() const override { return declaration_.params.size(); }
    Value call(Interpreter& interpreter, const std::vector<Value>& arguments) override;
    std::string toString() const override { return "<fn " + declaration_.name.text + ">"; }

private:
    const FunctionStmt& declaration_;
    std::shared_ptr<Environment> closure_;
};
