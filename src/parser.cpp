#include "parser.h"
#include <stdexcept>

// ---------- helpers ----------

const Token& Parser::advance() {
    if (!isAtEnd()) ++current_;
    return previous();
}

// If the current token is one of `types`, eat it and return true.
bool Parser::match(std::initializer_list<TokenType> types) {
    for (TokenType type : types) {
        if (check(type)) {
            advance();
            return true;
        }
    }
    return false;
}

const Token& Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    error(peek(), message);
}

void Parser::error(const Token& token, const std::string& message) const {
    std::string where = token.type == TokenType::End ? " (at end)" : " (at '" + token.text + "')";
    throw std::runtime_error("line " + std::to_string(token.line) + ": " + message + where);
}

// ---------- grammar ----------

ExprPtr Parser::parse() {
    ExprPtr expr = expression();
    if (!isAtEnd()) error(peek(), "Unexpected token.");
    return expr;
}

// expression -> term
ExprPtr Parser::expression() { return term(); }

// term -> factor ( ( "+" | "-" ) factor )*
ExprPtr Parser::term() {
    ExprPtr left = factor();
    while (match({TokenType::Plus, TokenType::Minus})) {
        Token op = previous();
        ExprPtr right = factor();
        left = std::make_unique<Binary>(std::move(left), op, std::move(right));
    }
    return left;
}

// factor -> unary ( ( "*" | "/" ) unary )*
// TODO (your task): add "%" here.
ExprPtr Parser::factor() {
    ExprPtr left = unary();
    while (match({TokenType::Star, TokenType::Slash,TokenType::Percent})) {
        Token op = previous();
        ExprPtr right = unary();
        left = std::make_unique<Binary>(std::move(left), op, std::move(right));
    }
    return left;
}

// unary -> ( "-" | "!" ) unary | primary
ExprPtr Parser::unary() {
    if (match({TokenType::Minus, TokenType::Bang})) {
        Token op = previous();
        ExprPtr right = unary();
        return std::make_unique<Unary>(op, std::move(right));
    }
    return primary();
}

// primary -> NUMBER | STRING | "true" | "false" | "null" | NAME | "(" expression ")"
ExprPtr Parser::primary() {
    if (match({TokenType::Number}))
        return std::make_unique<Literal>(Value(std::stod(previous().text)));
    if (match({TokenType::String}))
        return std::make_unique<Literal>(Value(previous().text));
    if (match({TokenType::True})) return std::make_unique<Literal>(Value(true));
    if (match({TokenType::False})) return std::make_unique<Literal>(Value(false));
    if (match({TokenType::Null})) return std::make_unique<Literal>(Value(std::monostate{}));
    if (match({TokenType::Identifier})) return std::make_unique<Variable>(previous());

    if (match({TokenType::LeftParen})) {
        ExprPtr inner = expression();
        consume(TokenType::RightParen, "Expect ')' after expression.");
        return std::make_unique<Grouping>(std::move(inner));
    }
    error(peek(), "Expect expression.");
}
