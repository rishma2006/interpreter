#pragma once
#include "ast.h"
#include "lexer.h"
#include <initializer_list>
#include <string>
#include <vector>

// Turns a list of tokens into an expression tree (AST).
// Throws std::runtime_error with a message if the code is not valid.
class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}
    // Reads the whole program: a list of statements.
    std::vector<StmtPtr> parseProgram();

private:
    // Statements.
    StmtPtr declaration();   // let ...;  fun ...  or a statement
    StmtPtr functionDeclaration();   // fun name(params) { ... }
    StmtPtr statement();     // print, if, { block }, or  expression;
    StmtPtr ifStatement();   // if ( ... ) ... else ...
    StmtPtr whileStatement(); // while ( ... ) ...
    StmtPtr forStatement();   // for ( ...; ...; ... ) ...
    StmtPtr expressionStatement();  // expression ;
    std::vector<StmtPtr> block();   // the statements inside { }

    // Expressions: one function per priority level, lowest priority first.
    ExprPtr expression();
    ExprPtr assignment();  // a = value
    ExprPtr logicOr();    // or
    ExprPtr logicAnd();   // and
    ExprPtr equality();   // == !=
    ExprPtr comparison(); // < <= > >=
    ExprPtr term();     // + -
    ExprPtr factor();   // * / %
    ExprPtr unary();    // - !
    ExprPtr call();     // f(x)
    ExprPtr primary();  // numbers, strings, names, ( )

    // Helpers to walk through the tokens.
    const Token& peek() const { return tokens_[current_]; }
    const Token& previous() const { return tokens_[current_ - 1]; }
    bool isAtEnd() const { return peek().type == TokenType::End; }
    bool check(TokenType type) const { return peek().type == type; }
    const Token& advance();
    bool match(std::initializer_list<TokenType> types);
    const Token& consume(TokenType type, const std::string& message);
    [[noreturn]] void error(const Token& token, const std::string& message) const;

    std::vector<Token> tokens_;
    std::size_t current_ = 0;
    int functionDepth_ = 0;   // how many functions we are inside (return needs >= 1)
    int loopDepth_ = 0;   // how many loops we are inside (break/continue need >= 1)
};
