#include "common.h"
#include "string.h"
#include "lexer.h"

#include "string.c"
#include "lexer.c"

////////////////////////////////////////////////////
// Tests

void lexer_print_token(Token token) {
    printf(
        "Token = Type: %-15s, Source: "STR_FMT"\n",
        token_type_names[token.type].ptr,
        STR_ARG(token.source->data)
    );
}

void lexer_print_every_token(Lexer *lexer) {
    Token token = {0};
    while (token.type != TK_EOF) {
        token = lexer_next_token(lexer);
        lexer_print_token(token);
    }
}

#define assert_lexer_next_token(lexer, in_type) \
    assert(lexer_next_token(lexer).type == (in_type))

int32 main() {
    Lexer lexer0 = {0};
    Source source0 = {S("Struct.Member = { Function() };")};
    lexer_init(&lexer0, &source0);
    assert_lexer_next_token(&lexer0, TK_IDENT);
    assert_lexer_next_token(&lexer0, TK_DOT);
    assert_lexer_next_token(&lexer0, TK_IDENT);
    assert_lexer_next_token(&lexer0, TK_EQ);
    assert_lexer_next_token(&lexer0, TK_LBRACE);
    assert_lexer_next_token(&lexer0, TK_IDENT);
    assert_lexer_next_token(&lexer0, TK_LPAREN);
    assert_lexer_next_token(&lexer0, TK_RPAREN);
    assert_lexer_next_token(&lexer0, TK_RBRACE);
    assert_lexer_next_token(&lexer0, TK_SEMICOLON);
    assert_lexer_next_token(&lexer0, TK_EOF);

    Lexer lexer1 = {0};
    Source source1 = {S("Value = 50")};
    lexer_init(&lexer1, &source1);
    assert_lexer_next_token(&lexer1, TK_IDENT);
    assert_lexer_next_token(&lexer1, TK_EQ);
    assert_lexer_next_token(&lexer1, TK_NUMBER);

    Lexer lexer2 = {0};
    Source source2 = {S("Struct.Member = { Function() };")};
    lexer_init(&lexer2, &source2);
    lexer_print_every_token(&lexer2);

    return 0;
}
