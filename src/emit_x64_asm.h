#pragma once

#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include "types.h"
#include "codegen_x64_asm.h"

extern char* asm_buff;

char* emit_x64_asm(X64_Asm x64);