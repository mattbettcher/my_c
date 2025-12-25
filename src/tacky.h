#pragma once

#include <string.h>
#include "types.h"
#include "ast.h"
#include "lex.h"

struct Value {
    enum class Type: u8 {
        Constant,
        Var,
    };
    Type type;
    union {
        i32 constant;   // will be a struct later?
        u32 ident;
    };
};

struct Instruction {
    enum class Type: u8 {
        Return,
        Unary,
    };

    Type type;
    union {
        struct {
            Value value;
        } ret;

        struct {
            TT op;
            Value src;
            Value dst;
        } unary;
    };
};

struct FuncDef {
    u32 name;
    Vec<Instruction> instructions;
};

struct Tacky {
    Vec<FuncDef> funcs;
};

Tacky* tacky_file(Ast* ast);
void print_tacky(Tacky* t);