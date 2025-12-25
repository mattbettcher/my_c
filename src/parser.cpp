#include "parser.h"


u32 cur = 0;

bool is_bin_op(TT t)
{
    switch (t) {
        case TT::Plus: case TT::Minus: case TT::Asterisk: case TT::Slash:
        case TT::Percent:
            return true;
        default: return false;
    }
}

u16 precedence(TT t)
{
    switch (t) {
        case TT::Plus: case TT::Minus: return 45;
        case TT::Asterisk: case TT::Slash: case TT::Percent: return 50;
        default: return 0;
    }
}

void expect(const char* tok)
{
    if (!strncmp(toks[cur].start, tok, strlen(tok))) {
        cur++;
    } else {
        printf("Expected %s found %*.s.", tok, toks[cur].len, toks[cur].start);
        exit(1);
    }
}

void expect(TT type)
{
    if (toks[cur].type != type) {
        printf("Expected %s found %*.s.", "todo", toks[cur].len, toks[cur].start);
        exit(1);
    }
    cur++;
}

i32 process_int_token()
{
    Token t = toks[cur++];
    if (t.type != TT::Number) {
        printf("Expected number but found %.*s", t.len, t.start);
        exit(1);
    }
    // Create a null-terminated string from the token
    char buffer[32];
    u32 len = t.len < 31 ? t.len : 31;
    strncpy(buffer, t.start, len);
    buffer[len] = '\0';
    
    // Convert to integer
    return atoll(buffer);
}

u32 identifier()
{
    if (toks[cur].type != TT::Ident) {
        printf("Expected identifier but found %.*s", toks[cur].len, toks[cur].start);
        exit(1);
    }
    u32 id = gIntern.intern(toks[cur].start, toks[cur].len);
    cur++;
    return id;
}

Expr* parse_factor(Ast* ast)
{
    switch (toks[cur].type) {
        case TT::Number:
            return ast->exprs.push(Expr { .c = { .value = process_int_token() }});
        case TT::Tilde: case TT::Minus: {
            TT op = toks[cur++].type;
            Expr* inner = parse_factor(ast);
            return ast->exprs.push(Expr { 
                .type = Expr::Type::Unary, 
                .unary = { .op = op, .expr = inner }
            });
        }
        case TT::OpenParen: {
            expect(TT::OpenParen);
            Expr* inner = parse_expr(ast, 0);
            expect(TT::CloseParen);
            return inner;
        }
        default: {
            printf("Error: expected atom, found %.*s", toks[cur].len, toks[cur].start);
            exit(1);
        }
    }
}

Expr* parse_expr(Ast* ast, u16 min_prec) 
{
    Expr* lhs = parse_factor(ast);
    TT next_tt = toks[cur].type;
    while (is_bin_op(next_tt) && precedence(next_tt) >= min_prec) {
        TT op = toks[cur++].type;
        Expr* rhs = parse_expr(ast, precedence(next_tt) + 1);
        lhs = ast->exprs.push(Expr { 
                .type = Expr::Type::Binary, 
                .bin = { .op = op, .lhs = lhs, .rhs = rhs }
            });
        next_tt = toks[cur].type;
    }
    return lhs;
}

Stmt* parse_statement(Ast* ast)
{
    // only return for now!
    expect(TT::Return);
    Expr* expr = parse_expr(ast, 0);
    expect(TT::Semicolon);
    return ast->stmts.push(Stmt { .type = Stmt::Type::Return, .ret = expr });
}

void parse_func(Ast* ast)
{
    expect("int");
    u32 id = identifier();
    expect(TT::OpenParen);
    expect(TT::Void);
    expect(TT::CloseParen);
    expect(TT::OpenBrace);
    Vec<Stmt*> stmts;
    stmts.push(parse_statement(ast));
    expect(TT::CloseBrace);
    ast->funcs.push({.name = id, .stmts = stmts});
}

Ast* parse_file()
{
    Ast* ast = (Ast*)malloc(sizeof(Ast));

    parse_func(ast);

    if (toks[cur].type != TT::Eof) {
        printf("End of file expected but found %.*s", toks[cur].len, toks[cur].start);
        exit(1);
    }
    return ast;
}