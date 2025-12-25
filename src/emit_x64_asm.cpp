#include "emit_x64_asm.h"

char* asm_buff;
char* asm_pos;
u16 indent = 0;

void emit_x64(const char* inst, ...)
{
    char buffer[1024];
    for (u8 i=0; i < indent; i++) {
        buffer[i] = ' ';
    }
    va_list args;
    va_start(args, inst);
    i32 len = vsnprintf(buffer + indent, sizeof(buffer), inst, args);
    va_end(args);
    strncpy(asm_pos, buffer, len + indent);
    asm_pos += len + indent;
}

char* emit_x64_operand(X64_Operand op)
{
    char* buff = (char*)malloc(32);
    switch (op.type) {
        case X64_Operand::Type::Imm: {
            u32 len = snprintf(buff, 32, "$%d", op.imm);
            buff[len] = '\0';
            return buff;
        }
        case X64_Operand::Type::Reg:{
            switch (op.reg) {
                case X64_Reg::AX: return "%eax";
                case X64_Reg::R10: return "%r10d";
                default: return "Error";
            }
        }
        case X64_Operand::Type::Stack: {
            u32 len = snprintf(buff, 32, "%d(%%rbp)", op.stack);
            buff[len] = '\0';
            return buff;
        }
        default:
            printf("Operand not supported");
            exit(1);
    }
}

void emit_x64_instruction(X64_Instruction i)
{
    switch (i.type) {
        case X64_Instruction::Type::AllocateStack:
            emit_x64("subq $%d, %%rsp\n", i.stack);
            break;
        case X64_Instruction::Type::Mov:
            emit_x64("movl %s, %s\n", emit_x64_operand(i.mov.src), emit_x64_operand(i.mov.dst));
            break;
        case X64_Instruction::Type::Ret:
            emit_x64("movq %%rbp, %%rsp\n");
            emit_x64("popq %%rbp\n");
            emit_x64("ret\n");
            break;
        case X64_Instruction::Type::Unary:
            switch (i.unary.op) {
                case '-':
                    emit_x64("negl %s\n", emit_x64_operand(i.unary.operand));
                    break;
                case '~':
                    emit_x64("notl %s\n", emit_x64_operand(i.unary.operand));
                    break;
                default:
                    printf("Unary operator not supported");
                    exit(1);
            }
            break;
        default:
            printf("X64 instruction not added to emit code yet!");
            exit(1);
    }
}

void emit_x64_func(X64_Fn fn)
{
    emit_x64("_%s:\n", gIntern.get(fn.name));
    indent += 2;
    // preamble
    emit_x64("pushq %%rbp\n");
    emit_x64("movq %%rsp, %%rbp\n");
    for (u32 i=0; i < fn.instructions.size; i++) {
        emit_x64_instruction(fn.instructions[i]);
    }
    indent -= 2;
}

char* emit_x64_asm(X64_Asm x64)
{
    if (asm_buff) { free(asm_buff); }
    asm_buff = (char*)malloc(10000);
    asm_pos = asm_buff;
    //emit_x64(".code64\n");
    emit_x64(".globl ");

    for (u32 i=0; i < x64.funcs.size; i++) {
        emit_x64("_%s \n", gIntern.get(x64.funcs[i].name));
    }

    //emit_x64(".text\n");

    for (u32 i=0; i < x64.funcs.size; i++) {
        emit_x64_func(x64.funcs[i]);
    }

    return asm_buff;
}