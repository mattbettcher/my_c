#pragma once

#include <string.h>
#include "types.h"
#include "ast.h"

extern Token* toks;

Token* tokenize(const char* src, u32 src_len);