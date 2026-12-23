#include "ast.h"
#include <sstream>

std::string Literal::toString() const {
    if (std::holds_alternative<std::monostate>(value)) return "null";
    if (const double* n = std::get_if<double>(&value)) {
        std::ostringstream out;
        out << *n;                       // prints 5 instead of 5.000000
        return out.str();
    }
    if (const bool* b = std::get_if<bool>(&value)) return *b ? "true" : "false";
    return "\"" + std::get<std::string>(value) + "\"";
}

std::string Variable::toString() const { return name.text; }

std::string Unary::toString() const {
    return "(" + op.text + " " + right->toString() + ")";
}

std::string Binary::toString() const {
    return "(" + op.text + " " + left->toString() + " " + right->toString() + ")";
}

std::string Grouping::toString() const {
    return "(group " + inner->toString() + ")";
}
