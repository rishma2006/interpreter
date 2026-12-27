#pragma once

class Interpreter;

// Adds all the built-in functions (len, push, str, input, sqrt ...) to the interpreter.
void registerBuiltins(Interpreter& interpreter);
