#pragma once

#include <string.h>
#include <stdarg.h>
#include "types.h"
#include "tacky.h"

extern char* asm_buff;

enum class X64_Reg: u8 {
    AX, R10
};

struct X64_Operand {
    enum class Type: u8 {
        Imm,
        Reg,
        Pseudo,
        Stack,
    };
    Type type;
    union {
        i32 imm;
        X64_Reg reg;
        u32 ident;
        i32 stack;
    };
};

struct X64_Instruction {
    enum class Type: u8 {
        Mov,
        Unary,
        AllocateStack,
        Ret,
    };

    Type type;
    union {
        struct {
            X64_Operand src;
            X64_Operand dst;
        } mov;

        struct {
            TT op;
            X64_Operand operand;
        } unary;
        i32 stack;
        // ret has no data
    };
};

struct X64_Fn {
    u32 name;
    Vec<X64_Instruction> instructions;
};

struct X64_Asm {
    Vec<X64_Fn> funcs;
};

X64_Asm *gen_x64_asm(Tacky *t);

void fix_pseudo(X64_Instruction *inst, SymbolTable<i32> &st, i32 &stack_idx);
