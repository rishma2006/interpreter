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

// program -> declaration* End
std::vector<StmtPtr> Parser::parseProgram() {
    std::vector<StmtPtr> program;
    while (!isAtEnd()) program.push_back(declaration());
    return program;
}

// declaration -> "fun" function | "let" NAME ( "=" expression )? ";" | statement
StmtPtr Parser::declaration() {
    if (match({TokenType::Fun})) return functionDeclaration();
    if (match({TokenType::Let})) {
        Token name = consume(TokenType::Identifier, "Expect variable name.");
        ExprPtr initializer;                       // stays null for "let a;"
        if (match({TokenType::Equal})) initializer = expression();
        consume(TokenType::Semicolon, "Expect ';' after variable declaration.");
        return std::make_unique<LetStmt>(name, std::move(initializer));
    }
    return statement();
}

// function -> NAME "(" ( NAME ( "," NAME )* )? ")" block
StmtPtr Parser::functionDeclaration() {
    Token name = consume(TokenType::Identifier, "Expect function name.");
    consume(TokenType::LeftParen, "Expect '(' after function name.");
    std::vector<Token> params;
    if (!check(TokenType::RightParen)) {
        do {
            if (params.size() >= 255) error(peek(), "Can't have more than 255 parameters.");
            params.push_back(consume(TokenType::Identifier, "Expect parameter name."));
        } while (match({TokenType::Comma}));
    }
    consume(TokenType::RightParen, "Expect ')' after parameters.");
    consume(TokenType::LeftBrace, "Expect '{' before function body.");

    int savedLoopDepth = loopDepth_;
    loopDepth_ = 0;                  // "break" cannot jump out of a function
    ++functionDepth_;
    std::vector<StmtPtr> body = block();
    --functionDepth_;
    loopDepth_ = savedLoopDepth;
    return std::make_unique<FunctionStmt>(name, std::move(params), std::move(body));
}

// statement -> print | if | while | block | expression ";"
StmtPtr Parser::statement() {
    if (match({TokenType::Return})) {
        Token keyword = previous();
        if (functionDepth_ == 0) error(keyword, "Can't return from top-level code.");
        ExprPtr value;
        if (!check(TokenType::Semicolon)) value = expression();
        consume(TokenType::Semicolon, "Expect ';' after return value.");
        return std::make_unique<ReturnStmt>(keyword, std::move(value));
    }
    if (match({TokenType::For})) return forStatement();
    if (match({TokenType::While})) return whileStatement();
    if (match({TokenType::Break})) {
        Token keyword = previous();
        if (loopDepth_ == 0) error(keyword, "Can't use 'break' outside of a loop.");
        consume(TokenType::Semicolon, "Expect ';' after 'break'.");
        return std::make_unique<BreakStmt>();
    }
    if (match({TokenType::Continue})) {
        Token keyword = previous();
        if (loopDepth_ == 0) error(keyword, "Can't use 'continue' outside of a loop.");
        consume(TokenType::Semicolon, "Expect ';' after 'continue'.");
        return std::make_unique<ContinueStmt>();
    }
    if (match({TokenType::If})) return ifStatement();
    if (match({TokenType::LeftBrace})) return std::make_unique<BlockStmt>(block());
    if (match({TokenType::Print})) {
        ExprPtr value = expression();
        consume(TokenType::Semicolon, "Expect ';' after value.");
        return std::make_unique<PrintStmt>(std::move(value));
    }
    return expressionStatement();
}

// expressionStatement -> expression ";"
StmtPtr Parser::expressionStatement() {
    ExprPtr expr = expression();
    consume(TokenType::Semicolon, "Expect ';' after expression.");
    return std::make_unique<ExprStmt>(std::move(expr));
}

// ifStmt -> "if" "(" expression ")" statement ( "else" statement )?
StmtPtr Parser::ifStatement() {
    consume(TokenType::LeftParen, "Expect '(' after 'if'.");
    ExprPtr condition = expression();
    consume(TokenType::RightParen, "Expect ')' after condition.");
    StmtPtr thenBranch = statement();
    StmtPtr elseBranch;                            // stays null when there is no else
    if (match({TokenType::Else})) elseBranch = statement();
    return std::make_unique<IfStmt>(std::move(condition), std::move(thenBranch),
                                    std::move(elseBranch));
}

// whileStmt -> "while" "(" expression ")" statement
StmtPtr Parser::whileStatement() {
    consume(TokenType::LeftParen, "Expect '(' after 'while'.");
    ExprPtr condition = expression();
    consume(TokenType::RightParen, "Expect ')' after condition.");
    ++loopDepth_;
    StmtPtr body = statement();
    --loopDepth_;
    return std::make_unique<WhileStmt>(std::move(condition), std::move(body));
}

// forStmt -> "for" "(" ( declaration | expressionStatement | ";" )
//                      expression? ";" expression? ")" statement
// A for loop is turned into a while loop:
//   for (init; cond; inc) body   ==>   { init;  while (cond) body, then inc }
StmtPtr Parser::forStatement() {
    consume(TokenType::LeftParen, "Expect '(' after 'for'.");

    StmtPtr initializer;                       // part 1: runs once
    if (match({TokenType::Semicolon})) {
        // no initializer
    } else if (check(TokenType::Let)) {
        initializer = declaration();           // let i = 0;
    } else {
        initializer = expressionStatement();   // i = 0;
    }

    ExprPtr condition;                         // part 2: checked before every round
    if (!check(TokenType::Semicolon)) condition = expression();
    consume(TokenType::Semicolon, "Expect ';' after loop condition.");

    ExprPtr increment;                         // part 3: runs after every round
    if (!check(TokenType::RightParen)) increment = expression();
    consume(TokenType::RightParen, "Expect ')' after for clauses.");

    ++loopDepth_;
    StmtPtr body = statement();
    --loopDepth_;

    if (!condition) condition = std::make_unique<Literal>(Value(true));   // for (;;) never ends by itself
    StmtPtr loop = std::make_unique<WhileStmt>(std::move(condition), std::move(body),
                                               std::move(increment));
    if (!initializer) return loop;

    // Wrap in a block so "i" only exists inside the loop.
    std::vector<StmtPtr> statements;
    statements.push_back(std::move(initializer));
    statements.push_back(std::move(loop));
    return std::make_unique<BlockStmt>(std::move(statements));
}

// block -> "{" declaration* "}"      (the "{" is already eaten)
std::vector<StmtPtr> Parser::block() {
    std::vector<StmtPtr> statements;
    while (!check(TokenType::RightBrace) && !isAtEnd()) statements.push_back(declaration());
    consume(TokenType::RightBrace, "Expect '}' after block.");
    return statements;
}

// expression -> assignment
ExprPtr Parser::expression() { return assignment(); }

// assignment -> NAME "=" assignment | or
ExprPtr Parser::assignment() {
    ExprPtr expr = logicOr();
    if (match({TokenType::Equal})) {
        Token equals = previous();
        ExprPtr value = assignment();              // a = b = 3 works (right to left)
        if (auto* variable = dynamic_cast<Variable*>(expr.get()))
            return std::make_unique<Assign>(variable->name, std::move(value));
        if (auto* index = dynamic_cast<Index*>(expr.get()))            // a[0] = value
            return std::make_unique<IndexAssign>(std::move(index->object), index->bracket,
                                                 std::move(index->index), std::move(value));
        error(equals, "Invalid assignment target.");
    }
    return expr;
}

// or -> and ( "or" and )*
ExprPtr Parser::logicOr() {
    ExprPtr left = logicAnd();
    while (match({TokenType::Or})) {
        Token op = previous();
        ExprPtr right = logicAnd();
        left = std::make_unique<Binary>(std::move(left), op, std::move(right));
    }
    return left;
}

// and -> equality ( "and" equality )*
ExprPtr Parser::logicAnd() {
    ExprPtr left = equality();
    while (match({TokenType::And})) {
        Token op = previous();
        ExprPtr right = equality();
        left = std::make_unique<Binary>(std::move(left), op, std::move(right));
    }
    return left;
}

// equality -> comparison ( ( "==" | "!=" ) comparison )*
ExprPtr Parser::equality() {
    ExprPtr left = comparison();
    while (match({TokenType::EqualEqual, TokenType::BangEqual})) {
        Token op = previous();
        ExprPtr right = comparison();
        left = std::make_unique<Binary>(std::move(left), op, std::move(right));
    }
    return left;
}

// comparison -> term ( ( "<" | "<=" | ">" | ">=" ) term )*
ExprPtr Parser::comparison() {
    ExprPtr left = term();
    while (match({TokenType::Less, TokenType::LessEqual,
                  TokenType::Greater, TokenType::GreaterEqual})) {
        Token op = previous();
        ExprPtr right = term();
        left = std::make_unique<Binary>(std::move(left), op, std::move(right));
    }
    return left;
}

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

// factor -> unary ( ( "*" | "/" | "%" ) unary )*
ExprPtr Parser::factor() {
    ExprPtr left = unary();
    while (match({TokenType::Star, TokenType::Slash, TokenType::Percent})) {
        Token op = previous();
        ExprPtr right = unary();
        left = std::make_unique<Binary>(std::move(left), op, std::move(right));
    }
    return left;
}

// unary -> ( "-" | "!" ) unary | call
ExprPtr Parser::unary() {
    if (match({TokenType::Minus, TokenType::Bang})) {
        Token op = previous();
        ExprPtr right = unary();
        return std::make_unique<Unary>(op, std::move(right));
    }
    return call();
}

// call -> primary ( "(" arguments? ")" | "[" expression "]" )*
ExprPtr Parser::call() {
    ExprPtr expr = primary();
    while (true) {                                   // f(1)(2)  and  a[0][1]  are allowed
        if (match({TokenType::LeftParen})) {
            std::vector<ExprPtr> arguments;
            if (!check(TokenType::RightParen)) {
                do {
                    if (arguments.size() >= 255) error(peek(), "Can't have more than 255 arguments.");
                    arguments.push_back(expression());
                } while (match({TokenType::Comma}));
            }
            Token paren = consume(TokenType::RightParen, "Expect ')' after arguments.");
            expr = std::make_unique<Call>(std::move(expr), paren, std::move(arguments));
        } else if (match({TokenType::LeftBracket})) {
            ExprPtr index = expression();
            Token bracket = consume(TokenType::RightBracket, "Expect ']' after index.");
            expr = std::make_unique<Index>(std::move(expr), bracket, std::move(index));
        } else {
            break;
        }
    }
    return expr;
}

// primary -> NUMBER | STRING | "true" | "false" | "null" | NAME | "(" expression ")" | "[" ... "]"
ExprPtr Parser::primary() {
    if (match({TokenType::Number}))
        return std::make_unique<Literal>(Value(std::stod(previous().text)));
    if (match({TokenType::String}))
        return std::make_unique<Literal>(Value(previous().text));
    if (match({TokenType::True})) return std::make_unique<Literal>(Value(true));
    if (match({TokenType::False})) return std::make_unique<Literal>(Value(false));
    if (match({TokenType::Null})) return std::make_unique<Literal>(Value(std::monostate{}));
    if (match({TokenType::Identifier})) return std::make_unique<Variable>(previous());

    if (match({TokenType::LeftBracket})) {                      // [1, 2, 3]
        std::vector<ExprPtr> elements;
        if (!check(TokenType::RightBracket)) {
            do {
                elements.push_back(expression());
            } while (match({TokenType::Comma}));
        }
        consume(TokenType::RightBracket, "Expect ']' after array elements.");
        return std::make_unique<ArrayLiteral>(std::move(elements));
    }

    if (match({TokenType::LeftParen})) {
        ExprPtr inner = expression();
        consume(TokenType::RightParen, "Expect ')' after expression.");
        return std::make_unique<Grouping>(std::move(inner));
    }
    error(peek(), "Expect expression.");
}
