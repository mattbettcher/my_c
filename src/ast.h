#pragma once

#include "types.h"

extern Interner gIntern;

enum TT : u8 { 
    Eof = 0,
    Ident,
    Number,
    Decrement,
    Void,
    Return,
    OpenParen = '(',
    CloseParen = ')',
    OpenBrace = '{',
    CloseBrace = '}',
    Semicolon = ';',
    Tilde = '~',
    Minus = '-',
    Plus = '+',
    Asterisk = '*',
    Slash = '/',
    Percent = '%',
};

struct Token {
    TT      type;
    char*   start;
    u8      len;
};

struct Const {
    // will be more later?
    i32 value;
};

struct Expr {
    enum class Type: u8 {
        Const,
        Paren,
        Unary,
        Binary,
    };

    Type type;
    union {
        Const c;
        Expr* paren;

        struct {
            TT op;
            Expr* expr;
        } unary;

        struct {
            TT op;
            Expr* lhs;
            Expr* rhs;
        } bin;
    };
};


struct Stmt {
    enum class Type: u8 {
        Return,
    };

    Type type;
    union {
        Expr* ret;
    };
};

struct Fn {
    u32 name;
    Vec<Stmt*> stmts;
};

struct Ast {
    // mem for all the things!
    Xar<Expr> exprs;
    Xar<Stmt> stmts;

    Vec<Fn> funcs;
    // todo more top level stuff?
};