#ifndef LEXER_H
#define LEXER_H

#include "common.h"
#include "string.h"

typedef struct {
    String data;
    String path;
} Source;

typedef struct Lexer {
    Source *source;
    size_t offset;

    size_t line;
} Lexer;

#define X_TOKENS    \
    X(TK_NONE)      \
    X(TK_IDENT)     \
    X(TK_NUMBER)    \
    X(TK_OP)        \
    X(TK_LPAREN)    \
    X(TK_RPAREN)    \
    X(TK_LBRACE)    \
    X(TK_RBRACE)    \
    X(TK_SEMICOLON) \
    X(TK_EQ)        \
    X(TK_DOT)       \
    X(TK_EOF)       \
    X(TK_ERR)       \
    X(TK_MAX)       \

#define X(NAME) NAME,
typedef enum {
    X_TOKENS
} TokenType;
#undef X

#define X(NAME) S(#NAME),
#ifndef TOKEN_TYPE_NAMES
extern
#endif
String token_type_names[TK_MAX + 1]
#ifdef TOKEN_TYPE_NAMES
= {
    X_TOKENS
}
#endif
;
#undef X

typedef struct Token {
    Source *source;
    String value; // {0} for Nil
    TokenType type;
} Token;

static inline void lexer_init(Lexer *lexer, Source *source) {
    *lexer = (Lexer){
        .offset = 0,
        .source = source,
    };
}

Token lexer_next_token(Lexer *lexer);

#endif // LEXER_H
