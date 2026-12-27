#pragma once
#include <string>
#include <vector>

enum class TokenType {
    // single and double character symbols
    LeftParen, RightParen, LeftBrace, RightBrace, Semicolon,
    Plus, Minus, Star, Slash, Percent,
    Bang, BangEqual, Equal, EqualEqual,
    Less, LessEqual, Greater, GreaterEqual,
    // literals
    Identifier, Number, String,
    // keywords
    Let, If, Else, While, Print, True, False, Null, And, Or,
    For, Break, Continue, Fun, Return, Comma, LeftBracket, RightBracket,
    End
};

struct Token {
    TokenType type;
    std::string text;
    int line;
};

// Turns source code into tokens. Throws std::runtime_error on bad input.
std::vector<Token> tokenize(const std::string& source);
