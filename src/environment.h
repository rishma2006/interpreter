#pragma once
#include "ast.h"
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>

// Thrown when a program breaks a rule while running (e.g. "hi" - 5).
struct RuntimeError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Remembers variables and their values for ONE scope.
// "enclosing" is the scope outside it (null for the global scope).
class Environment {
public:
    Environment() = default;
    explicit Environment(std::shared_ptr<Environment> enclosing)
        : enclosing_(std::move(enclosing)) {}

    void define(const std::string& name, Value value);   // let a = ...
    Value get(const Token& name) const;                   // reading a
    void assign(const Token& name, Value value);          // a = ...

private:
    std::unordered_map<std::string, Value> values_;
    std::shared_ptr<Environment> enclosing_;
};
