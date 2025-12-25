#include "parser.h"


u32 cur = 0;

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

Expr* parse_unary(Ast* ast)
{
    TT op = toks[cur++].type;
    Expr* e = parse_expr(ast);
    return ast->exprs.push(Expr { 
        .type = Expr::Type::Unary, 
        .unary = { .op = op, .expr = e }
    });
}
 
Expr* parse_expr(Ast* ast)
{
    switch (toks[cur].type) {
        case TT::Minus: case TT::Tilde:
            return parse_unary(ast);
        case TT::OpenParen: {
            expect(TT::OpenParen);
            Expr* e = parse_expr(ast);
            expect(TT::CloseParen);
            return e;
        }
        case TT::Number:
            return ast->exprs.push(Expr { .c = { .value = process_int_token() }});
        default:
            printf("Not supported!");
            exit(1);
    }
}

Stmt* parse_statement(Ast* ast)
{
    // only return for now!
    expect(TT::Return);
    Expr* expr = parse_expr(ast);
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