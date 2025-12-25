#pragma once

#include <string.h>
#include "types.h"
#include "ast.h"
#include "lex.h"

Ast* parse_file();
Expr* parse_expr(Ast* ast);