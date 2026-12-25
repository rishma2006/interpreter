#pragma once
#include "ast.h"
#include <stdexcept>
#include <string>
#include <unordered_map>

// Thrown when a program breaks a rule while running (e.g. "hi" - 5).
struct RuntimeError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Remembers variables and their values.
class Environment {
public:
    void define(const std::string& name, Value value);   // let a = ...
    Value get(const Token& name) const;                   // reading a
    void assign(const Token& name, Value value);          // a = ...

private:
    std::unordered_map<std::string, Value> values_;
};
