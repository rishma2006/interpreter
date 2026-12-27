#pragma once
#include "lexer.h"
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

struct Callable;   // something that can be called: a function (see callable.h)
struct Array;      // a list of values: [1, 2, 3]

// A value stored in the program: null, number, true/false, text, or a function.
using Value = std::variant<std::monostate, double, bool, std::string,
                          std::shared_ptr<Callable>, std::shared_ptr<Array>>;

// The list itself. It is shared: "let b = a;" gives the SAME list, not a copy.
struct Array {
    std::vector<Value> elements;
};

// Base class of every node in the tree.
struct Expr {
    virtual ~Expr() = default;
    // Shows the tree as text, e.g. (+ 1 (* 2 3)). Useful for testing.
    virtual std::string toString() const = 0;
};
using ExprPtr = std::unique_ptr<Expr>;

// A fixed value: 5, "hi", true, null
struct Literal : Expr {
    Value value;
    explicit Literal(Value v) : value(std::move(v)) {}
    std::string toString() const override;
};

// A variable name: a
struct Variable : Expr {
    Token name;
    explicit Variable(Token n) : name(std::move(n)) {}
    std::string toString() const override;
};

// One operator, one operand: -5, !x
struct Unary : Expr {
    Token op;
    ExprPtr right;
    Unary(Token o, ExprPtr r) : op(std::move(o)), right(std::move(r)) {}
    std::string toString() const override;
};

// Two operands: 1 + 2, a < b
struct Binary : Expr {
    ExprPtr left;
    Token op;
    ExprPtr right;
    Binary(ExprPtr l, Token o, ExprPtr r)
        : left(std::move(l)), op(std::move(o)), right(std::move(r)) {}
    std::string toString() const override;
};

// Brackets: (1 + 2)
struct Grouping : Expr {
    ExprPtr inner;
    explicit Grouping(ExprPtr e) : inner(std::move(e)) {}
    std::string toString() const override;
};

// Assignment: a = 5
struct Assign : Expr {
    Token name;
    ExprPtr value;
    Assign(Token n, ExprPtr v) : name(std::move(n)), value(std::move(v)) {}
    std::string toString() const override;
};

// A list: [1, 2, 3]
struct ArrayLiteral : Expr {
    std::vector<ExprPtr> elements;
    explicit ArrayLiteral(std::vector<ExprPtr> e) : elements(std::move(e)) {}
    std::string toString() const override;
};

// Reading one item: a[0]
struct Index : Expr {
    ExprPtr object;
    Token bracket;      // the "]" token, used for error line numbers
    ExprPtr index;
    Index(ExprPtr o, Token b, ExprPtr i)
        : object(std::move(o)), bracket(std::move(b)), index(std::move(i)) {}
    std::string toString() const override;
};

// Changing one item: a[0] = 5
struct IndexAssign : Expr {
    ExprPtr object;
    Token bracket;
    ExprPtr index;
    ExprPtr value;
    IndexAssign(ExprPtr o, Token b, ExprPtr i, ExprPtr v)
        : object(std::move(o)), bracket(std::move(b)), index(std::move(i)), value(std::move(v)) {}
    std::string toString() const override;
};

// A function call: fib(10), add(2, 3)
struct Call : Expr {
    ExprPtr callee;
    Token paren;                      // the ")" token, used for error line numbers
    std::vector<ExprPtr> arguments;
    Call(ExprPtr c, Token p, std::vector<ExprPtr> args)
        : callee(std::move(c)), paren(std::move(p)), arguments(std::move(args)) {}
    std::string toString() const override;
};

// ---------- Statements: things that DO something ----------
struct Stmt {
    virtual ~Stmt() = default;
    virtual std::string toString() const = 0;
};
using StmtPtr = std::unique_ptr<Stmt>;

// An expression used as a statement:  a = a + 1;
struct ExprStmt : Stmt {
    ExprPtr expr;
    explicit ExprStmt(ExprPtr e) : expr(std::move(e)) {}
    std::string toString() const override;
};

// print a + 2;
struct PrintStmt : Stmt {
    ExprPtr expr;
    explicit PrintStmt(ExprPtr e) : expr(std::move(e)) {}
    std::string toString() const override;
};

// let a = 5;   (initializer is null for "let a;")
struct LetStmt : Stmt {
    Token name;
    ExprPtr initializer;
    LetStmt(Token n, ExprPtr init) : name(std::move(n)), initializer(std::move(init)) {}
    std::string toString() const override;
};

// { ... }  a group of statements with its own variables
struct BlockStmt : Stmt {
    std::vector<StmtPtr> statements;
    explicit BlockStmt(std::vector<StmtPtr> s) : statements(std::move(s)) {}
    std::string toString() const override;
};

// if (condition) thenBranch else elseBranch   (elseBranch may be null)
struct IfStmt : Stmt {
    ExprPtr condition;
    StmtPtr thenBranch;
    StmtPtr elseBranch;
    IfStmt(ExprPtr c, StmtPtr t, StmtPtr e)
        : condition(std::move(c)), thenBranch(std::move(t)), elseBranch(std::move(e)) {}
    std::string toString() const override;
};

// while (condition) body
// "increment" is only used by for loops: it runs after every round,
// even when the body ends with "continue".
struct WhileStmt : Stmt {
    ExprPtr condition;
    StmtPtr body;
    ExprPtr increment;   // may be null
    WhileStmt(ExprPtr c, StmtPtr b, ExprPtr inc = nullptr)
        : condition(std::move(c)), body(std::move(b)), increment(std::move(inc)) {}
    std::string toString() const override;
};

// break;     leave the loop now
struct BreakStmt : Stmt {
    std::string toString() const override;
};

// continue;  jump to the next round of the loop
struct ContinueStmt : Stmt {
    std::string toString() const override;
};

// fun name(params) { body }
struct FunctionStmt : Stmt {
    Token name;
    std::vector<Token> params;
    std::vector<StmtPtr> body;
    FunctionStmt(Token n, std::vector<Token> p, std::vector<StmtPtr> b)
        : name(std::move(n)), params(std::move(p)), body(std::move(b)) {}
    std::string toString() const override;
};

// return value;    (value may be missing)
struct ReturnStmt : Stmt {
    Token keyword;
    ExprPtr value;   // may be null
    ReturnStmt(Token k, ExprPtr v) : keyword(std::move(k)), value(std::move(v)) {}
    std::string toString() const override;
};
