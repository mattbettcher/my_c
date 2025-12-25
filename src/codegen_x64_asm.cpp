#include "codegen_x64_asm.h"

i32 stack_usage = 0;

X64_Instruction gen_mov(Value dst, Value src)
{
    X64_Operand dst_op, src_op;

    switch (dst.type) {
        case Value::Type::Constant: 
            printf("Error: 'dst' cannot be a constant."); 
            exit(1);
        case Value::Type::Var: 
            dst_op = {
                .type = X64_Operand::Type::Pseudo,
                .ident = dst.ident
            };
            break;
    }

    switch (src.type) {
        case Value::Type::Constant: 
            src_op = {
                .type = X64_Operand::Type::Imm,
                .imm = src.constant
            };
            break;
        case Value::Type::Var: 
            src_op = {
                .type = X64_Operand::Type::Pseudo,
                .ident = src.ident
            };
            break;
    }

    X64_Instruction mov = {
        .type = X64_Instruction::Type::Mov,
        .mov = {
            .dst = dst_op,
            .src = src_op
        }
    };

    return mov;
}

X64_Instruction gen_mov(X64_Reg dst, Value src)
{
    X64_Operand src_op;

    switch (src.type) {
        case Value::Type::Constant: 
            src_op = {
                .type = X64_Operand::Type::Imm,
                .imm = src.constant
            };
            break;
        case Value::Type::Var: 
            src_op = {
                .type = X64_Operand::Type::Pseudo,
                .ident = src.ident
            };
            break;
    }

    X64_Instruction mov = {
        .type = X64_Instruction::Type::Mov,
        .mov = {
            .dst = { .type = X64_Operand::Type::Reg, .reg = dst },
            .src = src_op
        }
    };

    return mov;
}

X64_Instruction gen_unary(Value dst, TT op)
{
    X64_Operand dst_op;

    switch (dst.type) {
        case Value::Type::Constant: 
            printf("Error: 'dst' cannot be a constant."); 
            exit(1);
        case Value::Type::Var: 
            dst_op = {
                .type = X64_Operand::Type::Pseudo,
                .ident = dst.ident
            };
            break;
    }

    X64_Instruction mov = {
        .type = X64_Instruction::Type::Unary,
        .unary = {
            .op = op,
            .operand = dst_op
        }
    };

    return mov;
}

Vec<X64_Instruction> gen_x64_instruction(Instruction i)
{
    Vec<X64_Instruction> insts;
    switch (i.type) {
        case Instruction::Type::Unary:
            insts.push(gen_mov(i.unary.dst, i.unary.src));
            insts.push(gen_unary(i.unary.dst, i.unary.op));
            break;
        case Instruction::Type::Return:
            insts.push(gen_mov(X64_Reg::AX, i.ret.value));
            insts.push({ .type = X64_Instruction::Type::Ret});
            break;
    }
    return insts;
}

X64_Fn gen_x64_func(FuncDef fn)
{
    X64_Fn func;
    func.name = fn.name;
    for (u32 i=0; i < fn.instructions.size; i++) {
        func.instructions.append(gen_x64_instruction(fn.instructions[i]));
    }
    return func;
}

X64_Asm* gen_x64_asm(Tacky* t)
{
    X64_Asm* x64 = (X64_Asm*)malloc(sizeof(X64_Asm));

    for (u32 i=0; i < t->funcs.size; i++) {
        // gen with pseudo registers
        x64->funcs.push(gen_x64_func(t->funcs[i]));
        // replace pseudo registers
        SymbolTable<i32> st;
        i32 stack_idx = -4;
        for (u32 k=0; k < x64->funcs[i].instructions.size; k++) {
            X64_Instruction* inst = &x64->funcs[i].instructions[k];
            switch (inst->type) {
                case X64_Instruction::Type::Mov:
                    switch (inst->mov.dst.type) {
                        case X64_Operand::Type::Pseudo: {
                            const char* name = gIntern.get(inst->mov.dst.ident);
                            u32 len = strnlen(name, 32);
                            i32* sym = st.find(name, len);
                            if (!sym) {
                                sym = st.insert(name, len, stack_idx);
                                stack_idx -= 4;
                            } 
                            inst->mov.dst.type = X64_Operand::Type::Stack;
                            inst->mov.dst.stack = *sym;
                        } break;
                    }
                    switch (inst->mov.src.type) {
                        case X64_Operand::Type::Pseudo: {
                            const char* name = gIntern.get(inst->mov.src.ident);
                            u32 len = strnlen(name, 32);
                            i32* sym = st.find(name, len);
                            if (!sym) {
                                sym = st.insert(name, len, stack_idx);
                                stack_idx -= 4;
                            } 
                            inst->mov.src.type = X64_Operand::Type::Stack;
                            inst->mov.src.stack = *sym;
                        } break;
                    }
                    break;
                case X64_Instruction::Type::Unary:
                    switch (inst->unary.operand.type) {
                        case X64_Operand::Type::Pseudo: {
                            const char* name = gIntern.get(inst->unary.operand.ident);
                            u32 len = strnlen(name, 32);
                            i32* sym = st.find(name, len);
                            if (!sym) {
                                sym = st.insert(name, len, stack_idx);
                                stack_idx -= 4;
                            } 
                            inst->unary.operand.type = X64_Operand::Type::Stack;
                            inst->unary.operand.stack = *sym;
                        } break;
                    }
                    break;
            }
        }
        stack_usage = abs(stack_idx + 4);
        x64->funcs[i].instructions.insert(0, {
        .type = X64_Instruction::Type::AllocateStack,
        .stack = stack_usage
    });
    }

    for (u32 i=0; i < x64->funcs.size; i++) {
        for (u32 k=0; k < x64->funcs[i].instructions.size; k++) {
            X64_Instruction* inst = &x64->funcs[i].instructions[k];
            if (inst->type == X64_Instruction::Type::Mov && 
                inst->mov.dst.type == inst->mov.src.type) {
                // use scratch register
                X64_Operand dst = inst->mov.dst;
                X64_Operand src = inst->mov.src;
                x64->funcs[i].instructions.replace_at(k, {
                    .type = X64_Instruction::Type::Mov,
                    .mov {
                        .src = src,
                        .dst = { 
                            .type = X64_Operand::Type::Reg,
                            .reg = X64_Reg::R10
                        }
                    }
                });

                x64->funcs[i].instructions.insert(k + 1, {
                    .type = X64_Instruction::Type::Mov,
                    .mov {
                        .src = { 
                            .type = X64_Operand::Type::Reg,
                            .reg = X64_Reg::R10
                        },
                        .dst = dst
                    }
                });
                k++; // Skip the newly inserted instruction
            }
        }
    }

    return x64;
}