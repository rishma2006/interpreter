#pragma once
#include "ast.h"
#include "environment.h"
#include <functional>
#include <memory>
#include <stdexcept>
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

// A native function throws this when it gets wrong arguments.
// The interpreter adds the line number and turns it into a runtime error.
struct NativeError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// A function that is written in C++ and comes built into the language: len, push, pop ...
class NativeFunction : public Callable {
public:
    using Body = std::function<Value(const std::vector<Value>&)>;

    NativeFunction(std::string name, std::size_t arity, Body body)
        : name_(std::move(name)), arity_(arity), body_(std::move(body)) {}

    std::size_t arity() const override { return arity_; }
    Value call(Interpreter&, const std::vector<Value>& arguments) override { return body_(arguments); }
    std::string toString() const override { return "<native fn " + name_ + ">"; }

private:
    std::string name_;
    std::size_t arity_;
    Body body_;
};
