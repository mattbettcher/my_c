#include "lex.h"

Token* toks = 0;
u32 cur_tok = 0;
char* pos = 0;

inline void ident()
{
    char* start = pos;
    while (pos++) {
        char c = *pos;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') continue;
        break;
    }
    u8 len = pos - start;

    // Check for keywords
    if (len == 6 && strncmp(start, "return", 6) == 0) {
        toks[cur_tok++] = { .len = len, .start = start, .type = TT::Return };
        return;
    }
    if (len == 4 && strncmp(start, "void", 4) == 0) {
        toks[cur_tok++] = { .len = len, .start = start, .type = TT::Void };
        return;
    }
    
    toks[cur_tok++] = { .len = len, .start = start, .type = TT::Ident };
}

inline void number()
{
    char* start = pos;
    while (pos) {
        char c = *pos;
        if (c >= '0' && c <= '9') { pos++; continue; }
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
            printf("Error: Invalid number format - alphabetic character '%c' in number!\n", c);
            exit(1);
        }
        break;
    }
    u8 len = pos - start;
    toks[cur_tok++] = { .len = len, .start = start, .type = TT::Number };
}

inline void symbol()
{
    char* start = pos;
    switch (*pos++) {
        case '(': case ')': case '{': case '}': case ';': case '~': 
        case '+': case '*': case '/': case '%':
            break;
        case '-': {
            if (*pos == '-') {
                pos++;
                toks[cur_tok++] = { .len = 2, .start = start, .type = TT::Decrement };
                return;
            }
            break;
        }
        default: printf("Symbol '%c' not handled!", *pos); exit(1);
    }
    u8 len = pos - start;
    toks[cur_tok++] = { .len = len, .start = start, .type = static_cast<TT>(*(pos-1)) };
}

Token* tokenize(const char* src, u32 src_len)
{
    if (toks) free(toks);
    toks = (Token*)malloc(sizeof(Token)* src_len);
    pos = (char*)src;

    while (pos != src + src_len) {
        switch (*pos) {
            case ' ': case '\t':
                pos++;
                continue;
            case '\n':
                pos++;
                continue;
            case 'a' ... 'z':
            case 'A' ... 'Z':
            case '_':
                ident();
                break;
            
            case '0' ... '9':
                number();
                break;
            default:
                symbol();
                break;
        }
    }

    toks[cur_tok++] = { .len = 0, .type = TT::Eof };

    return toks;
}
