#include "builtins.h"
#include "callable.h"
#include "interpreter.h"
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>

using Args = std::vector<Value>;

// ---- helpers ----

static double numberArg(const Value& value, const char* function) {
    if (const double* number = std::get_if<double>(&value)) return *number;
    throw NativeError(std::string(function) + "() needs a number.");
}

static std::shared_ptr<Array> listArg(const Value& value, const char* function) {
    if (const auto* array = std::get_if<std::shared_ptr<Array>>(&value)) return *array;
    throw NativeError(std::string(function) + "() needs a list.");
}

// Turns "42", " 3.5 " or "-7" into a number. Returns false for "abc" or "".
static bool parseNumber(const std::string& text, double& result) {
    const char* start = text.c_str();
    char* end = nullptr;
    result = std::strtod(start, &end);
    if (end == start) return false;                  // nothing was read
    while (*end == ' ' || *end == '\t') ++end;       // allow spaces at the end
    return *end == '\0';                             // the whole text must be used
}

// ---- the built-in functions ----

void registerBuiltins(Interpreter& interpreter) {
    // ----- lists and text -----

    // len(x): number of items in a list, or characters in a string
    interpreter.defineNative("len", 1, [](const Args& args) -> Value {
        if (const auto* array = std::get_if<std::shared_ptr<Array>>(&args[0]))
            return static_cast<double>((*array)->elements.size());
        if (const std::string* text = std::get_if<std::string>(&args[0]))
            return static_cast<double>(text->size());
        throw NativeError("len() needs a list or a string.");
    });

    // push(list, value): adds at the end, gives back the list
    interpreter.defineNative("push", 2, [](const Args& args) -> Value {
        listArg(args[0], "push")->elements.push_back(args[1]);
        return args[0];
    });

    // pop(list): removes the last item and gives it back
    interpreter.defineNative("pop", 1, [](const Args& args) -> Value {
        auto& items = listArg(args[0], "pop")->elements;
        if (items.empty()) throw NativeError("Can't pop from an empty list.");
        Value last = items.back();
        items.pop_back();
        return last;
    });

    // ----- converting and checking types -----

    // str(x): any value as text.  str(5) -> "5"
    interpreter.defineNative("str", 1, [](const Args& args) -> Value {
        return Interpreter::stringify(args[0]);
    });

    // num(x): text as a number.  num("42") -> 42
    interpreter.defineNative("num", 1, [](const Args& args) -> Value {
        if (std::holds_alternative<double>(args[0])) return args[0];
        if (const std::string* text = std::get_if<std::string>(&args[0])) {
            double result;
            if (parseNumber(*text, result)) return result;
            throw NativeError("num() can't turn \"" + *text + "\" into a number.");
        }
        throw NativeError("num() needs a string or a number.");
    });

    // type(x): "number", "string", "bool", "null", "list" or "function"
    interpreter.defineNative("type", 1, [](const Args& args) -> Value {
        const Value& v = args[0];
        if (std::holds_alternative<double>(v)) return std::string("number");
        if (std::holds_alternative<std::string>(v)) return std::string("string");
        if (std::holds_alternative<bool>(v)) return std::string("bool");
        if (std::holds_alternative<std::shared_ptr<Array>>(v)) return std::string("list");
        if (std::holds_alternative<std::shared_ptr<Callable>>(v)) return std::string("function");
        return std::string("null");
    });

    // ----- input and time -----

    // input(prompt): shows the prompt, reads one line. Gives null at end of input.
    interpreter.defineNative("input", 1, [](const Args& args) -> Value {
        std::cout << Interpreter::stringify(args[0]) << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) return Value();     // no more input
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return line;
    });

    // clock(): seconds since the program started. Subtract two readings to time something.
    interpreter.defineNative("clock", 0, [](const Args&) -> Value {
        return static_cast<double>(std::clock()) / CLOCKS_PER_SEC;
    });

    // ----- maths -----

    interpreter.defineNative("abs", 1, [](const Args& args) -> Value {
        return std::fabs(numberArg(args[0], "abs"));
    });
    interpreter.defineNative("floor", 1, [](const Args& args) -> Value {
        return std::floor(numberArg(args[0], "floor"));
    });
    interpreter.defineNative("sqrt", 1, [](const Args& args) -> Value {
        double n = numberArg(args[0], "sqrt");
        if (n < 0) throw NativeError("sqrt() can't take a negative number.");
        return std::sqrt(n);
    });
    interpreter.defineNative("pow", 2, [](const Args& args) -> Value {
        return std::pow(numberArg(args[0], "pow"), numberArg(args[1], "pow"));
    });
    interpreter.defineNative("min", 2, [](const Args& args) -> Value {
        return std::fmin(numberArg(args[0], "min"), numberArg(args[1], "min"));
    });
    interpreter.defineNative("max", 2, [](const Args& args) -> Value {
        return std::fmax(numberArg(args[0], "max"), numberArg(args[1], "max"));
    });
}
