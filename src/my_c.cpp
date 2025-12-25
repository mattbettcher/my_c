#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include "types.h"
#include "file.h"
#include "lex.h"
#include "parser.h"
#include "tacky.h"
#include "codegen_x64_asm.h"
#include "emit_x64_asm.h"

Interner gIntern;

i32 call_command(const char* command, ...)
{
    char buffer[2048];
    va_list args;
    va_start(args, command);
    vsnprintf(buffer, sizeof(buffer), command, args);
    va_end(args);
    
    return system(buffer);
}

i32 main(i32 argc, char** argv)
{
    bool lex_only = false;
    bool parse_only = false;
    bool tacky_only = false;
    bool codegen_only = false;
    bool asm_only = false;

    for (i32 arg=1; arg < argc; arg++) {
        if (argv[arg]) {
            if (!strcmp(argv[arg], "--lex")) {
                lex_only = true;
                continue;
            }
            if (!strcmp(argv[arg], "--parse")) {
                parse_only = true;
                continue;
            }
            if (!strcmp(argv[arg], "--tacky")) {
                tacky_only = true;
                continue;
            }
            if (!strcmp(argv[arg], "--codegen")) {
                codegen_only = true;
                continue;
            }
            if (!strcmp(argv[arg], "--asm")) {
                asm_only = true;
                continue;
            }
        }

        // Preprocess the input file
        const char* input_filename = argv[arg];
        const char* input_filename_no_ext = remove_extension(input_filename);
        const char* preprocessed_filename = add_extension(input_filename_no_ext, ".i");

        if (call_command("gcc -E -P %s -o %s", input_filename, preprocessed_filename)) {
            printf("Error with preprocessing file: %s", input_filename);
        }

        size_t preprocessed_len = 0;
        const char* preprocessed_input = read_file(preprocessed_filename, &preprocessed_len);

        toks = tokenize(preprocessed_input, preprocessed_len);
        if (lex_only) return 0;

        Ast* ast = parse_file();
        if (parse_only) return 0;

        Tacky* tacky = tacky_file(ast);
        if (tacky_only) return 0;

        X64_Asm* x64_asm = gen_x64_asm(tacky);
        if (codegen_only) return 0;

        char* asm_str = emit_x64_asm(*x64_asm);
        const char* asm_filename = add_extension(input_filename_no_ext, ".s");
        write_file(asm_filename, asm_str);
        if (asm_only) return 0;

        if (call_command("clang -arch x86_64 %s -o %s", asm_filename, input_filename_no_ext)) {
            printf("Error: Assembly/linking failed: %s", input_filename);
        }

        // Clean up temporary files
        remove(preprocessed_filename);
        remove(asm_filename);
    }

    return 0;
}