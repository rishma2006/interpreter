#include "environment.h"

static void undefined(const Token& name) {
    throw RuntimeError("line " + std::to_string(name.line) +
                       ": Undefined variable '" + name.text + "'.");
}

void Environment::define(const std::string& name, Value value) {
    values_[name] = std::move(value);
}

Value Environment::get(const Token& name) const {
    auto it = values_.find(name.text);
    if (it == values_.end()) undefined(name);
    return it->second;
}

void Environment::assign(const Token& name, Value value) {
    auto it = values_.find(name.text);
    if (it == values_.end()) undefined(name);   // you must "let" a variable first
    it->second = std::move(value);
}
