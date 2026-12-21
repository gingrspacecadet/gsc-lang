#include <ctype.h>
#include "unicode.h"
#include "lexer.h"

__attribute_maybe_unused__
private uint8 peek(Lexer *lexer) {
    if (lexer->offset >= lexer->source->data.len) return 0;

    return lexer->source->data.ptr[lexer->offset];
}

__attribute_maybe_unused__
private uint8 consume(Lexer *lexer) {
    if (lexer->offset >= lexer->source->data.len) return 0;

    return lexer->source->data.ptr[lexer->offset++];
}

typedef enum {
    UDE_OK,
    UDE_EOF,
    UDE_INVALID_LEAD_BYTE,
    UDE_TRUNCATED,
    UDE_NOT_CONTINUE,
    UDE_OOB,
} UTF8DecodeError;

private UTF8DecodeError next_codepoint(Lexer *lexer, uint32 *out) {
    if (lexer->offset >= lexer->source->data.len) {
        return UDE_EOF;
    }

    uint64 i = lexer->offset;
    uint8 b0 = lexer->source->data.ptr[i++];

    uint32 cp;
    uint32 min;
    unsigned continuation_count;

    if (b0 < 0x80) {
        cp = b0;
        min = 0;
        continuation_count = 0;
    } else if ((b0 & 0xE0) == 0xC0) {
        cp = b0 & 0x1F;
        min = 0x80;
        continuation_count = 1;
    } else if ((b0 & 0xF0) == 0xE0) {
        cp = b0 & 0x0F;
        min = 0x800;
        continuation_count = 2;
    } else if ((b0 & 0xF8) == 0xF0) {
        cp = b0 & 0x07;
        min = 0x10000;
        continuation_count = 3;
    } else {
        return UDE_INVALID_LEAD_BYTE;
    }

    for (unsigned n = 0; n < continuation_count; ++n) {
        if (i >= lexer->source->data.len) {
            return UDE_TRUNCATED;
        }

        uint8 b = lexer->source->data.ptr[i++];
        if ((b & 0xC0) != 0x80) {
            return UDE_NOT_CONTINUE;
        }

        cp = (cp << 6) | (b & 0x3F);
    }

    if (cp < min || cp > 0x10FFFF ||
        (cp >= 0xD800 && cp <= 0xDFFF)) {
        return UDE_OOB;
    }

    lexer->offset = i;
    if (out) *out = cp;
    return UDE_OK;
}


private bool is_whitespace(Lexer *lexer, uint32 cp) {
    if (cp == '\n') lexer->line++;
    return (cp >= 0x9 && cp <= 0xD) || cp == 0x85 || cp_is_cat_zl(cp) || cp_is_cat_zp(cp) || cp_is_cat_zs(cp);
}

#define TOKEN_EOF (Token){.type = TK_EOF, .source = lexer->source}
#define NEXT_CODEPOINT(CP)                      \
    do {                                        \
        switch (next_codepoint(lexer, &CP)) {   \
            case UDE_EOF: return TOKEN_EOF;     \
            case UDE_OK: break;                 \
            default: assert(!"Invalid UTF8\n"); \
        }                                       \
    } while (0)

private Token handle_ident(Lexer *lexer) {
    size_t start = lexer->offset;

    next_codepoint(lexer, NULL);
    size_t chkpt = lexer->offset;

    uint32 cp;
    NEXT_CODEPOINT(cp);
    while (cp_is_xid_continue(cp)) {
        chkpt = lexer->offset;
        NEXT_CODEPOINT(cp);
    }

    lexer->offset = chkpt;

    return (Token){
        .type = TK_IDENT,
        .source = lexer->source,
        .value = (String){
            .ptr = &lexer->source->data.ptr[start],
            .len = lexer->offset - start,
        },
    };
}

private Token handle_digit(Lexer *lexer) {
    size_t start = lexer->offset;

    uint32 cp;
    NEXT_CODEPOINT(cp);
    while (cp < 0x80 && isdigit(cp)) {
        NEXT_CODEPOINT(cp);
    }
    lexer->offset--;

    return (Token){
        .type = TK_NUMBER,
        .source = lexer->source,
        .value = (String){
            .ptr = &lexer->source->data.ptr[start],
            .len = lexer->offset - start,
        },
    };
}

private Token handle_op(Lexer *lexer) {
    size_t start = lexer->offset;

    next_codepoint(lexer, NULL);

    return (Token){
        .type = TK_OP,
        .source = lexer->source,
        .value = (String){
            .ptr = &lexer->source->data.ptr[start],
            .len = lexer->offset - start,
        },
    };
}

private bool state_is_zero(Lexer *lexer) {
    return !lexer || !lexer->source;
}

Token lexer_next_token(Lexer *lexer) {
    if (state_is_zero(lexer)) assert(!"call lexer_init first");

    size_t start = lexer->offset;

    uint32 cp;
    NEXT_CODEPOINT(cp);

    for (;;) {
        // Handle whitespace
        while (is_whitespace(lexer, cp)) {
            NEXT_CODEPOINT(cp);
        }
        start = lexer->offset - 1;

        // Handle single-line comments
        if (cp == '/') {
            uint32 cp2;
            next_codepoint(lexer, &cp2);
            if (cp2 == '/') {
                while (cp2 != '\n') {
                    NEXT_CODEPOINT(cp2);
                }
                continue;
            } else {
                lexer->offset = start;
            }
        }

        if (cp_is_xid_start(cp)) {
            lexer->offset = start;
            return handle_ident(lexer);
        }

        if (cp < 0x80 && isdigit(cp)) {
            lexer->offset = start;
            return handle_digit(lexer);
        }

        switch (cp) {
            case '{': return (Token){.type = TK_LBRACE,     .source = lexer->source};
            case '}': return (Token){.type = TK_RBRACE,     .source = lexer->source};
            case '(': return (Token){.type = TK_LPAREN,     .source = lexer->source};
            case ')': return (Token){.type = TK_RPAREN,     .source = lexer->source};
            case '.': return (Token){.type = TK_DOT,        .source = lexer->source};
            case ';': return (Token){.type = TK_SEMICOLON,  .source = lexer->source};
            case '=': return (Token){.type = TK_EQ,         .source = lexer->source};

            default: {
                if (cp_is_cat_p(cp) || cp_is_cat_s(cp)) {
                    lexer->offset = start;
                    return handle_op(lexer);
                }

                fprintf(stderr, "Unknown character %.1ls\n", &cp);
                assert(NULL);
            }
        }
    }
}
