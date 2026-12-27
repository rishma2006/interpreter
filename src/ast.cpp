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
    if (const std::string* text = std::get_if<std::string>(&value)) return "\"" + *text + "\"";
    return "<object>";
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

std::string Assign::toString() const {
    return "(= " + name.text + " " + value->toString() + ")";
}

std::string ExprStmt::toString() const { return "(expr " + expr->toString() + ")"; }

std::string PrintStmt::toString() const { return "(print " + expr->toString() + ")"; }

std::string LetStmt::toString() const {
    return "(let " + name.text + " " + (initializer ? initializer->toString() : "null") + ")";
}

std::string BlockStmt::toString() const {
    std::string text = "(block";
    for (const StmtPtr& stmt : statements) text += " " + stmt->toString();
    return text + ")";
}

std::string IfStmt::toString() const {
    std::string text = "(if " + condition->toString() + " " + thenBranch->toString();
    if (elseBranch) text += " " + elseBranch->toString();
    return text + ")";
}

std::string WhileStmt::toString() const {
    std::string text = "(while " + condition->toString() + " " + body->toString();
    if (increment) text += " " + increment->toString();
    return text + ")";
}

std::string BreakStmt::toString() const { return "(break)"; }

std::string ContinueStmt::toString() const { return "(continue)"; }

std::string Call::toString() const {
    std::string text = "(call " + callee->toString();
    for (const ExprPtr& arg : arguments) text += " " + arg->toString();
    return text + ")";
}

std::string FunctionStmt::toString() const {
    std::string text = "(fun " + name.text + " (";
    for (std::size_t i = 0; i < params.size(); ++i) text += (i ? " " : "") + params[i].text;
    text += ")";
    for (const StmtPtr& stmt : body) text += " " + stmt->toString();
    return text + ")";
}

std::string ReturnStmt::toString() const {
    return value ? "(return " + value->toString() + ")" : "(return)";
}

std::string ArrayLiteral::toString() const {
    std::string text = "(array";
    for (const ExprPtr& element : elements) text += " " + element->toString();
    return text + ")";
}

std::string Index::toString() const {
    return "(index " + object->toString() + " " + index->toString() + ")";
}

std::string IndexAssign::toString() const {
    return "(index= " + object->toString() + " " + index->toString() + " " + value->toString() + ")";
}
