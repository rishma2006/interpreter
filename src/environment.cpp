#include "environment.h"

[[noreturn]] static void undefined(const Token& name) {
    throw RuntimeError("line " + std::to_string(name.line) +
                       ": Undefined variable '" + name.text + "'.");
}

void Environment::define(const std::string& name, Value value) {
    values_[name] = std::move(value);                     // always in THIS scope
}

// Look here first, then in the outer scope, then the next one, and so on.
Value Environment::get(const Token& name) const {
    auto it = values_.find(name.text);
    if (it != values_.end()) return it->second;
    if (enclosing_) return enclosing_->get(name);
    undefined(name);
}

void Environment::assign(const Token& name, Value value) {
    auto it = values_.find(name.text);
    if (it != values_.end()) {
        it->second = std::move(value);
        return;
    }
    if (enclosing_) {
        enclosing_->assign(name, std::move(value));
        return;
    }
    undefined(name);                                      // you must "let" a variable first
}
