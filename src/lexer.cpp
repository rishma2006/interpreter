#include "lexer.h"
#include <cctype>
#include <stdexcept>
#include <unordered_map>

static bool isDigit(char c) { return std::isdigit(static_cast<unsigned char>(c)); }
static bool isAlpha(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }

std::vector<Token> tokenize(const std::string& src) {
    using T = TokenType;
    static const std::unordered_map<std::string, T> keywords = {
        {"let", T::Let}, {"if", T::If}, {"else", T::Else}, {"while", T::While},
        {"print", T::Print}, {"true", T::True}, {"false", T::False},
        {"null", T::Null}, {"and", T::And}, {"or", T::Or},
        {"for", T::For}, {"break", T::Break}, {"continue", T::Continue},
        {"fun", T::Fun}, {"return", T::Return}};

    std::vector<Token> tokens;
    std::size_t i = 0;
    int line = 1;

    // Looks ahead without going past the end.
    auto peek = [&](std::size_t offset) {
        return i + offset < src.size() ? src[i + offset] : '\0';
    };
    auto add = [&](T type, std::size_t length) {
        tokens.push_back({type, src.substr(i, length), line});
        i += length;
    };
    // For operators that may be followed by '=', such as < and <=.
    auto maybeEqual = [&](T single, T withEqual) {
        if (peek(1) == '=') add(withEqual, 2);
        else add(single, 1);
    };
    auto fail = [&](const std::string& message) {
        throw std::runtime_error("line " + std::to_string(line) + ": " + message);
    };

    while (i < src.size()) {
        char c = src[i];
        switch (c) {
            case ' ': case '\t': case '\r': ++i; break;
            case '\n': ++line; ++i; break;
            case '(': add(T::LeftParen, 1); break;
            case ')': add(T::RightParen, 1); break;
            case '{': add(T::LeftBrace, 1); break;
            case '}': add(T::RightBrace, 1); break;
            case ';': add(T::Semicolon, 1); break;
            case ',': add(T::Comma, 1); break;
            case '[': add(T::LeftBracket, 1); break;
            case ']': add(T::RightBracket, 1); break;
            case '+': add(T::Plus, 1); break;
            case '-': add(T::Minus, 1); break;
            case '*': add(T::Star, 1); break;
            case '%': add(T::Percent, 1); break;
            case '/':
                if (peek(1) == '/') {   // comment: skip to end of line
                    while (i < src.size() && src[i] != '\n') ++i;
                } else add(T::Slash, 1);
                break;
            case '!': maybeEqual(T::Bang, T::BangEqual); break;
            case '=': maybeEqual(T::Equal, T::EqualEqual); break;
            case '<': maybeEqual(T::Less, T::LessEqual); break;
            case '>': maybeEqual(T::Greater, T::GreaterEqual); break;
            case '"': {
                std::size_t end = src.find('"', i + 1);
                if (end == std::string::npos) fail("unterminated string");
                // The token text excludes the quotes.
                tokens.push_back({T::String, src.substr(i + 1, end - i - 1), line});
                for (; i <= end; ++i)
                    if (src[i] == '\n') ++line;
                break;
            }
            default:
                if (isDigit(c)) {
                    std::size_t n = 1;
                    while (isDigit(peek(n))) ++n;
                    if (peek(n) == '.' && isDigit(peek(n + 1))) {
                        ++n;
                        while (isDigit(peek(n))) ++n;
                    }
                    add(T::Number, n);
                } else if (isAlpha(c)) {
                    std::size_t n = 1;
                    while (isAlpha(peek(n)) || isDigit(peek(n))) ++n;
                    auto it = keywords.find(src.substr(i, n));
                    add(it == keywords.end() ? T::Identifier : it->second, n);
                } else {
                    fail(std::string("unexpected character '") + c + "'");
                }
        }
    }
    tokens.push_back({T::End, "", line});
    return tokens;
}
