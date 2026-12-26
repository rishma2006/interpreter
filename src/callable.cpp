#include "callable.h"
#include "interpreter.h"

Value Function::call(Interpreter& interpreter, const std::vector<Value>& arguments) {
    // Every call gets its own new scope, inside the scope where the function was defined.
    auto scope = std::make_shared<Environment>(closure_);
    for (std::size_t i = 0; i < declaration_.params.size(); ++i)
        scope->define(declaration_.params[i].text, arguments[i]);

    try {
        interpreter.executeBlock(declaration_.body, scope);
    } catch (const ReturnSignal& signal) {
        return signal.value;               // "return x;" lands here
    }
    return Value();                        // no return statement: result is null
}
