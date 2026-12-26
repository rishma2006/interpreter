#include "interpreter.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>

void Interpreter::fail(const Token& token, const std::string& message) {
    throw RuntimeError("line " + std::to_string(token.line) + ": " + message);
}

// Only null and false count as "false". Everything else counts as "true".
bool Interpreter::isTruthy(const Value& value) {
    if (std::holds_alternative<std::monostate>(value)) return false;
    if (const bool* b = std::get_if<bool>(&value)) return *b;
    return true;
}

std::string Interpreter::stringify(const Value& value) {
    if (std::holds_alternative<std::monostate>(value)) return "null";
    if (const bool* b = std::get_if<bool>(&value)) return *b ? "true" : "false";
    if (const double* n = std::get_if<double>(&value)) {
        std::ostringstream out;
        out << std::setprecision(15) << *n;   // 7 not 7.000000, 0.3 not 0.30000000000000004
        return out.str();
    }
    return std::get<std::string>(value);
}

void Interpreter::interpret(const std::vector<StmtPtr>& program) {
    for (const StmtPtr& stmt : program) {
        // REPL only: a top-level expression like "1 + 2" shows its value.
        auto* exprStmt = dynamic_cast<const ExprStmt*>(stmt.get());
        if (echoExpressions && exprStmt)
            std::cout << stringify(evaluate(*exprStmt->expr)) << '\n';
        else
            execute(*stmt);
    }
}

// Does what one statement says.
void Interpreter::execute(const Stmt& stmt) {
    if (auto* s = dynamic_cast<const PrintStmt*>(&stmt)) {
        std::cout << stringify(evaluate(*s->expr)) << '\n';
    } else if (auto* s = dynamic_cast<const LetStmt*>(&stmt)) {
        Value value;                                   // starts as null
        if (s->initializer) value = evaluate(*s->initializer);
        environment_->define(s->name.text, value);
    } else if (auto* s = dynamic_cast<const BlockStmt*>(&stmt)) {
        // A block gets a NEW scope whose parent is the current scope.
        executeBlock(s->statements, std::make_shared<Environment>(environment_));
    } else if (auto* s = dynamic_cast<const IfStmt*>(&stmt)) {
        if (isTruthy(evaluate(*s->condition))) execute(*s->thenBranch);
        else if (s->elseBranch) execute(*s->elseBranch);
    } else if (auto* s = dynamic_cast<const WhileStmt*>(&stmt)) {
        // Check the condition again before every round.
        while (isTruthy(evaluate(*s->condition))) {
            try {
                execute(*s->body);
            } catch (const BreakSignal&) {
                break;                                  // leave the loop
            } catch (const ContinueSignal&) {
                // skip the rest of the body, go on with the next round
            }
            if (s->increment) evaluate(*s->increment);  // for loops: i = i + 1
        }
    } else if (dynamic_cast<const BreakStmt*>(&stmt)) {
        throw BreakSignal{};
    } else if (dynamic_cast<const ContinueStmt*>(&stmt)) {
        throw ContinueSignal{};
    } else if (auto* s = dynamic_cast<const ExprStmt*>(&stmt)) {
        evaluate(*s->expr);
    }
}

// Runs statements inside `env`, then always goes back to the old scope,
// even if a runtime error happens in the middle.
void Interpreter::executeBlock(const std::vector<StmtPtr>& statements,
                               std::shared_ptr<Environment> env) {
    struct Restore {
        std::shared_ptr<Environment>& slot;
        std::shared_ptr<Environment> old;
        ~Restore() { slot = old; }
    } restore{environment_, environment_};
    environment_ = std::move(env);
    for (const StmtPtr& stmt : statements) execute(*stmt);
}

// Looks at which kind of node this is and handles it.
Value Interpreter::evaluate(const Expr& expr) {
    if (auto* node = dynamic_cast<const Literal*>(&expr)) return node->value;
    if (auto* node = dynamic_cast<const Grouping*>(&expr)) return evaluate(*node->inner);
    if (auto* node = dynamic_cast<const Unary*>(&expr)) return evalUnary(*node);
    if (auto* node = dynamic_cast<const Binary*>(&expr)) return evalBinary(*node);
    if (auto* node = dynamic_cast<const Variable*>(&expr)) return environment_->get(node->name);
    if (auto* node = dynamic_cast<const Assign*>(&expr)) {
        Value value = evaluate(*node->value);
        environment_->assign(node->name, value);
        return value;
    }
    throw RuntimeError("Unknown expression.");
}

Value Interpreter::evalUnary(const Unary& expr) {
    Value right = evaluate(*expr.right);       // first work out the inside
    if (expr.op.type == TokenType::Minus) {
        if (const double* n = std::get_if<double>(&right)) return -*n;
        fail(expr.op, "Operand must be a number.");
    }
    return !isTruthy(right);                   // "!"
}

Value Interpreter::evalBinary(const Binary& expr) {
    const TokenType type = expr.op.type;

    // "and" / "or" may skip the right side, so handle them first.
    if (type == TokenType::Or) {
        Value left = evaluate(*expr.left);
        return isTruthy(left) ? left : evaluate(*expr.right);
    }
    if (type == TokenType::And) {
        Value left = evaluate(*expr.left);
        return !isTruthy(left) ? left : evaluate(*expr.right);
    }

    Value left = evaluate(*expr.left);
    Value right = evaluate(*expr.right);
    const double* l = std::get_if<double>(&left);    // null if left is not a number
    const double* r = std::get_if<double>(&right);
    const bool numbers = l && r;

    switch (type) {
        case TokenType::EqualEqual: return left == right;
        case TokenType::BangEqual:  return left != right;
        case TokenType::Plus:
            if (numbers) return *l + *r;
            if (std::holds_alternative<std::string>(left) &&
                std::holds_alternative<std::string>(right))
                return std::get<std::string>(left) + std::get<std::string>(right);
            fail(expr.op, "Operands must be two numbers or two strings.");
        case TokenType::Minus:
            if (!numbers) fail(expr.op, "Operands must be numbers.");
            return *l - *r;
        case TokenType::Star:
            if (!numbers) fail(expr.op, "Operands must be numbers.");
            return *l * *r;
        case TokenType::Slash:
            if (!numbers) fail(expr.op, "Operands must be numbers.");
            if (*r == 0) fail(expr.op, "Division by zero.");
            return *l / *r;
        case TokenType::Percent:
            if (!numbers) fail(expr.op, "Operands must be numbers.");
            if (*r == 0) fail(expr.op, "Modulo by zero.");
            return std::fmod(*l, *r);
        case TokenType::Greater:
            if (!numbers) fail(expr.op, "Operands must be numbers.");
            return *l > *r;
        case TokenType::GreaterEqual:
            if (!numbers) fail(expr.op, "Operands must be numbers.");
            return *l >= *r;
        case TokenType::Less:
            if (!numbers) fail(expr.op, "Operands must be numbers.");
            return *l < *r;
        case TokenType::LessEqual:
            if (!numbers) fail(expr.op, "Operands must be numbers.");
            return *l <= *r;
        default: break;
    }
    fail(expr.op, "Unknown operator.");
}
