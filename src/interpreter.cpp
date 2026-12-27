#include "interpreter.h"
#include "callable.h"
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

// Text for a value inside a list: strings get quotes, lists are printed as [a, b].
static std::string repr(const Value& value, int depth) {
    if (const auto* array = std::get_if<std::shared_ptr<Array>>(&value)) {
        if (depth > 20) return "[...]";                 // a list that contains itself
        std::string text = "[";
        const auto& items = (*array)->elements;
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (i > 0) text += ", ";
            text += repr(items[i], depth + 1);
        }
        return text + "]";
    }
    if (const std::string* text = std::get_if<std::string>(&value))
        if (depth > 0) return "\"" + *text + "\"";
    return Interpreter::stringify(value);
}

std::string Interpreter::stringify(const Value& value) {
    if (std::holds_alternative<std::shared_ptr<Array>>(value)) return repr(value, 0);
    if (std::holds_alternative<std::monostate>(value)) return "null";
    if (const bool* b = std::get_if<bool>(&value)) return *b ? "true" : "false";
    if (const double* n = std::get_if<double>(&value)) {
        std::ostringstream out;
        out << std::setprecision(15) << *n;   // 7 not 7.000000, 0.3 not 0.30000000000000004
        return out.str();
    }
    if (const auto* function = std::get_if<std::shared_ptr<Callable>>(&value))
        return (*function)->toString();
    return std::get<std::string>(value);
}

void Interpreter::defineNative(const std::string& name, std::size_t arity,
                               std::function<Value(const std::vector<Value>&)> body) {
    auto native = std::make_shared<NativeFunction>(name, arity, std::move(body));
    environment_->define(name, Value(std::shared_ptr<Callable>(native)));
}

// Functions that exist from the start, without writing "fun".
Interpreter::Interpreter() {
    // len(x): number of items in a list, or characters in a string
    defineNative("len", 1, [](const std::vector<Value>& args) -> Value {
        if (const auto* array = std::get_if<std::shared_ptr<Array>>(&args[0]))
            return static_cast<double>((*array)->elements.size());
        if (const std::string* text = std::get_if<std::string>(&args[0]))
            return static_cast<double>(text->size());
        throw NativeError("len() needs a list or a string.");
    });

    // push(list, value): adds at the end, gives back the list
    defineNative("push", 2, [](const std::vector<Value>& args) -> Value {
        const auto* array = std::get_if<std::shared_ptr<Array>>(&args[0]);
        if (!array) throw NativeError("push() needs a list as the first argument.");
        (*array)->elements.push_back(args[1]);
        return args[0];
    });

    // pop(list): removes the last item and gives it back
    defineNative("pop", 1, [](const std::vector<Value>& args) -> Value {
        const auto* array = std::get_if<std::shared_ptr<Array>>(&args[0]);
        if (!array) throw NativeError("pop() needs a list.");
        auto& items = (*array)->elements;
        if (items.empty()) throw NativeError("Can't pop from an empty list.");
        Value last = items.back();
        items.pop_back();
        return last;
    });
}

void Interpreter::interpret(std::vector<StmtPtr> program) {
    // Keep the program alive: functions defined in it may be called later.
    programs_.push_back(std::move(program));
    for (const StmtPtr& stmt : programs_.back()) {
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
    } else if (auto* s = dynamic_cast<const FunctionStmt*>(&stmt)) {
        // Make the function and remember the scope it was created in.
        auto function = std::make_shared<Function>(*s, environment_);
        environment_->define(s->name.text, Value(std::shared_ptr<Callable>(function)));
    } else if (auto* s = dynamic_cast<const ReturnStmt*>(&stmt)) {
        Value value;                                    // "return;" gives null
        if (s->value) value = evaluate(*s->value);
        throw ReturnSignal{value};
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
    if (auto* node = dynamic_cast<const Call*>(&expr)) return evalCall(*node);
    if (auto* node = dynamic_cast<const Index*>(&expr)) return evalIndex(*node);
    if (auto* node = dynamic_cast<const IndexAssign*>(&expr)) return evalIndexAssign(*node);
    if (auto* node = dynamic_cast<const ArrayLiteral*>(&expr)) {
        auto array = std::make_shared<Array>();
        for (const ExprPtr& element : node->elements) array->elements.push_back(evaluate(*element));
        return array;
    }
    if (auto* node = dynamic_cast<const Variable*>(&expr)) return environment_->get(node->name);
    if (auto* node = dynamic_cast<const Assign*>(&expr)) {
        Value value = evaluate(*node->value);
        environment_->assign(node->name, value);
        return value;
    }
    throw RuntimeError("Unknown expression.");
}

Value Interpreter::evalCall(const Call& expr) {
    Value callee = evaluate(*expr.callee);
    std::vector<Value> arguments;
    for (const ExprPtr& argument : expr.arguments) arguments.push_back(evaluate(*argument));

    auto* function = std::get_if<std::shared_ptr<Callable>>(&callee);
    if (!function) fail(expr.paren, "Can only call functions.");
    if (arguments.size() != (*function)->arity())
        fail(expr.paren, "Expected " + std::to_string((*function)->arity()) +
                         " arguments but got " + std::to_string(arguments.size()) + ".");

    // Stop endless recursion with an error instead of crashing.
    struct DepthGuard {
        int& depth;
        explicit DepthGuard(int& d) : depth(d) { ++depth; }
        ~DepthGuard() { --depth; }
    } guard(callDepth_);
    if (callDepth_ > kMaxCallDepth)
        fail(expr.paren, "Stack overflow (too many nested calls).");

    try {
        return (*function)->call(*this, arguments);
    } catch (const NativeError& error) {
        fail(expr.paren, error.what());                  // add the line number
    }
}

// Checks that the index is a whole number inside 0 .. length-1.
std::size_t Interpreter::checkIndex(const Token& bracket, const Value& index, std::size_t length) {
    const double* number = std::get_if<double>(&index);
    if (!number) fail(bracket, "Index must be a number.");
    if (*number != std::floor(*number)) fail(bracket, "Index must be a whole number.");
    if (*number < 0 || *number >= static_cast<double>(length))
        fail(bracket, "Index " + stringify(index) + " is out of range (length " +
                      std::to_string(length) + ").");
    return static_cast<std::size_t>(*number);
}

Value Interpreter::evalIndex(const Index& expr) {
    Value object = evaluate(*expr.object);
    Value index = evaluate(*expr.index);
    if (const auto* array = std::get_if<std::shared_ptr<Array>>(&object)) {
        const auto& items = (*array)->elements;
        return items[checkIndex(expr.bracket, index, items.size())];
    }
    if (const std::string* text = std::get_if<std::string>(&object))
        return std::string(1, (*text)[checkIndex(expr.bracket, index, text->size())]);
    fail(expr.bracket, "Only lists and strings can be indexed.");
}

Value Interpreter::evalIndexAssign(const IndexAssign& expr) {
    Value object = evaluate(*expr.object);
    Value index = evaluate(*expr.index);
    const auto* array = std::get_if<std::shared_ptr<Array>>(&object);
    if (!array) fail(expr.bracket, "Only lists can be changed by index.");
    std::size_t position = checkIndex(expr.bracket, index, (*array)->elements.size());
    Value value = evaluate(*expr.value);
    (*array)->elements[position] = value;
    return value;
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
