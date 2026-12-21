#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include "string.h"
#include "arena.h"

typedef struct Parser {
    Lexer *lexer;
    Arena *arena;
    Token next[3];
} Parser;

#define X_AST           \
    X(AST_NONE)         \
    X(AST_LIST)         \
    X(AST_IF)           \
    X(AST_WHILE)        \
    X(AST_FUNC)         \
    X(AST_FUNC_TYPE)    \
    X(AST_CALL)         \
    X(AST_MATCH)        \
    X(AST_CASE)         \
    X(AST_DECL)         \
    X(AST_IDENT)        \
    X(AST_NUMBER)       \
    X(AST_BLOCK)        \
    X(AST_MODULE)       \
    X(AST_MAX)

#define X(NAME) NAME,
typedef enum AstType {
    X_AST
} AstType;
#undef X

#define X(NAME) S(#NAME),
#ifndef AST_TYPE_NAMES
extern
#endif
String ast_type_names[]
#ifdef AST_TYPE_NAMES
= {
    X_AST
}
#endif
;
#undef X

typedef struct AstNode AstNode;
typedef struct AstNode {
    AstType  type;
    String   name;
    AstNode *next;
    union AstExpr {
        /* "if" expr expr ("else" expr)? */
        /* done */
        struct AstIf {
            AstNode *cond_expr;
            AstNode *then_expr;
            AstNode *else_expr;
        } if_expr;
        /* "while" expr expr */
        /* done */
        struct AstWhile {
            AstNode *cond_expr;
            AstNode *loop_expr;
        } while_expr;
        /* open */
        struct AstMatch {
            AstNode *cond_expr;
            AstNode *case_list;
        } match_expr;
        /* open */
        struct AstCase {
            AstNode *type_expr; // can also be typical expr
            AstNode *name_expr; // only if type_expr is a type
            AstNode *body_expr;
        } case_expr;
        /* "func" expr "(" (decl)? ("," decl)?* ")" expr */
        /* done, must change */
        struct AstFunc {
            AstNode *decl_list;
            AstNode *body_expr;
            AstNode *return_expr;
        } func_expr;
        /* "func" expr "(" (expr)? ("," expr)?* ")" */
        /* done */
        struct AstFuncType {
            AstNode *type_list;
            AstNode *return_expr;
        } func_type;
        /* ident "(" (("." ident "=")? expr)? ("," ("." ident "=")? expr)?* ")" */
        /* wip */
        struct AstCall {
            AstNode *name_expr;
            AstNode *name_list;
            AstNode *args_list;
        } call_expr;
        /* expr ident ("=" expr)? */
        /* wip */
        struct AstDecl {
            AstNode *type_expr;
            AstNode *name_expr;
            AstNode *body_expr;
        } decl_expr;
        /* "{" (expr ";"?)?* "}" */
        /* done */
        struct AstBlock {
            AstNode *body_list;
        } block_expr;
        /* (expr)?* EOF */
        /* done */
        struct AstModule {
            AstNode *decl_list;
        } module_expr;
    } u;
} AstNode;

typedef enum PostfixRule {
    PRULE_NONE,
    PRULE_NO_CALL = 0x01,
    PRULE_NO_DECL = 0x02,
} PostfixRule;

typedef enum InfixPrec {
    PREC_NONE,
} InfixPrec;

typedef struct Checkpoint {
    size_t offset;
    size_t line;
    Token  next[3];
} Checkpoint;


void parser_init(Parser *parser, Arena *arena, Lexer *lexer);
AstNode *parser_run(Parser *parser);

#endif // PARSER_H
