#include "tacky.h"

u32 temp_count = 0;

u32 make_temp()
{
    char t[32];
    u32 len = snprintf(t, 32, "temp.%d", temp_count++);
    return gIntern.intern(t, len);
}

Value tacky_expr(Expr* e, Vec<Instruction>& instructions)
{
    switch (e->type) {
        case Expr::Type::Const:
            return Value{ .type = Value::Type::Constant, .constant = e->c.value };
        case Expr::Type::Paren:
            return tacky_expr(e->paren, instructions);
        case Expr::Type::Unary:
            Value dst = { 
                .type = Value::Type::Var, 
                .ident = make_temp(),
            };
            instructions.push({
                .type = Instruction::Type::Unary,
                .unary {
                    .op = e->unary.op,
                    .src = tacky_expr(e->unary.expr, instructions),
                    .dst = dst
                }
            });
            return dst;
    }
}

void tacky_statement(Stmt* s, Vec<Instruction>& instructions)
{
    switch (s->type) {
        case Stmt::Type::Return:
            Value ret = tacky_expr(s->ret, instructions);
            instructions.push({
                .type = Instruction::Type::Return,
                .ret.value = ret
            });
            break;
    }
}

FuncDef tacky_func(Fn fn) 
{
    Vec<Instruction> instructions;

    for (u32 i=0; i < fn.stmts.size; i++) {
        tacky_statement(fn.stmts[i], instructions);
    }

    return FuncDef {
        .name = fn.name,
        .instructions = instructions
    };
}

Tacky* tacky_file(Ast* ast)
{
    Tacky* t = (Tacky*)malloc(sizeof(Tacky));

    for (u32 i=0; i < ast->funcs.size; i++) {
        t->funcs.push(tacky_func(ast->funcs[i]));
    }

    return t;
}

void print_value(Value v)
{
    if (v.type == Value::Type::Constant) {
        printf("Const(%d)", v.constant);
    } else {
        printf("Var(%s)", gIntern.get(v.ident));
    }
}

void print_instruction(Instruction instr)
{
    switch (instr.type) {
        case Instruction::Type::Unary:
            printf("    Unary: ");
            print_value(instr.unary.dst);
            printf(" = %c ", (char)instr.unary.op);
            print_value(instr.unary.src);
            printf("\n");
            break;
        case Instruction::Type::Return:
            printf("    return ");
            print_value(instr.ret.value);
            printf("\n");
            break;
    }
}

void print_function(FuncDef func)
{
    printf("function %s:\n", gIntern.get(func.name));
    for (u32 i = 0; i < func.instructions.size; i++) {
        print_instruction(func.instructions[i]);
    }
}

void print_tacky(Tacky* t)
{
    for (u32 i = 0; i < t->funcs.size; i++) {
        print_function(t->funcs[i]);
        printf("\n");
    }
}