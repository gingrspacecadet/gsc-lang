#include "parser.h"
#include "list.h"
#include "common.h"
#include "arena.h"

/////////////////////////////////////
// Helpers

private Token view_token(Parser *parser, uint32 n) {
    assert(n < 3 && "view_token");
    return parser->next[n];
}

private Token next_token(Parser *parser) {
    parser->next[0] = parser->next[1];
    parser->next[1] = parser->next[2];
    parser->next[2] = lexer_next_token(parser->lexer);
    return parser->next[0];
}

private AstNode *alloc_ast_node(Parser *parser) {
    AstNode *node = arena_calloc(parser->arena, sizeof(AstNode));
    assert(node && "Buy memory!");
    return node;
}

//private AstNode *unwrap_node(AstNode *ast, AstType type) {
//    switch (type) {
//        case AST_IF     : return ast->u.if_expr;
//        case AST_WHILE  : return ast->u.while_expr;
//        case AST_FUNC   : return ast->u.func_expr;
//        case AST_CALL   : return ast->u.call_expr;
//        case AST_DECL   : return ast->u.decl_expr;
//        case AST_BLOCK  : return ast->u.block_expr;
//        case AST_MODULE : return ast->u.module_expr;
//        default         : return ast;
//    }
//}


/////////////////////////////////////
// Make nodes

private AstNode *make_ident(Parser *parser, String ident) {
    AstNode *expr = alloc_ast_node(parser);
    expr->type = AST_IDENT;
    expr->name = ident;
    return expr;
}

private AstNode *make_number(Parser *parser, String number) {
    AstNode *expr = alloc_ast_node(parser);
    expr->type = AST_NUMBER;
    expr->name = number;
    return expr;
}

private AstNode *make_if(Parser *parser, AstNode *ce, AstNode *te, AstNode *ee) {
    AstNode *expr = alloc_ast_node(parser);
    expr->type = AST_IF;
    expr->u.if_expr.cond_expr = ce;
    expr->u.if_expr.then_expr = te;
    expr->u.if_expr.else_expr = ee;
    return expr;
}

private AstNode *make_while(Parser *parser, AstNode *ce, AstNode *le) {
    AstNode *expr = alloc_ast_node(parser);
    expr->type = AST_WHILE;
    expr->u.while_expr.cond_expr = ce;
    expr->u.while_expr.loop_expr = le;
    return expr;
}

private AstNode *make_func(Parser  *parser, AstNode *re, AstNode *dl, AstNode *be) {
    AstNode *expr = alloc_ast_node(parser);
    expr->type = AST_FUNC;
    expr->u.func_expr.return_expr = re;
    expr->u.func_expr.decl_list   = dl;
    expr->u.func_expr.body_expr   = be;
    return expr;
}

private AstNode *make_block(Parser *parser, AstNode *bl) {
    AstNode *expr = alloc_ast_node(parser);
    expr->type = AST_BLOCK;
    expr->u.block_expr.body_list = bl;
    return expr;
}

private AstNode *make_call(
        Parser  *parser   , AstNode *name_expr,
        AstNode *name_list, AstNode *args_list
) {
    AstNode *expr = alloc_ast_node(parser);
    expr->type = AST_CALL;
    expr->u.call_expr.name_expr = name_expr;
    expr->u.call_expr.name_list = name_list;
    expr->u.call_expr.args_list = args_list;
    return expr;
}

private AstNode *make_decl(Parser *parser, AstNode *te, AstNode *ne, AstNode *be) {
    AstNode *expr = alloc_ast_node(parser);
    expr->type = AST_DECL;
    expr->u.decl_expr.type_expr = te;
    expr->u.decl_expr.name_expr = ne;
    expr->u.decl_expr.body_expr = be;
    return expr;
}

private AstNode *make_list(Parser *parser) {
    AstNode *expr = alloc_ast_node(parser);
    expr->type = AST_LIST;
    return expr;
}

/////////////////////////////////////
// Dumb errors

private void print_source_error(Parser *parser, Token token) {
    size_t token_len = parser->next[0].value.len + parser->next[1].value.len + 2;
    size_t offset =  parser->lexer->offset - token_len;
    Source source = *parser->lexer->source;
    String text = { source.data.ptr + offset, source.data.len - offset };
    printf(
        STR_FMT":%ld: Unexpected Token "STR_FMT" in \n"STR_FMT"\n", 
        STR_ARG(source.path),
        parser->lexer->line + 1,
        STR_ARG(token_type_names[token.type]),
        STR_ARG(text)
    );
}

// TODO: too lazy rn, but parser shouldnt be an assumed name
#define assert_token(token, type) \
    assert_token_ex(parser, token, type, __FILE__, __LINE__, __func__)

private void assert_token_ex(
        Parser *parser, Token token, TokenType type,
        const char *file, int line, const char *func
) {
    if (token.type != type) {
        printf(
            "%s:%d:%s: Expected "STR_FMT", got "STR_FMT"\n",
            file, line, func,
            STR_ARG(token_type_names[type]),
            STR_ARG(token_type_names[token.type])
        );
        print_source_error(parser, token);
    }
    assert(token.type == type);
}

/////////////////////////////////////
// Checkpoint

private Checkpoint __attribute__((unused))
save_checkpoint(Parser *parser) {
    return (Checkpoint) {
        .offset  = parser->lexer->offset,
        .line    = parser->lexer->line,
        .next[0] = parser->next[0],
        .next[1] = parser->next[1],
        .next[2] = parser->next[2],
    };
    parser->try = true;
}

private void __attribute__((unused))
load_checkpoint(Parser *parser, Checkpoint checkpoint) {
    parser->lexer->offset = checkpoint.offset;
    parser->lexer->line   = checkpoint.line;
    parser->next[0]       = checkpoint.next[0];
    parser->next[1]       = checkpoint.next[1];
    parser->next[2]       = checkpoint.next[2];
    parser->try = false;
}

/////////////////////////////////////
// Forward Declarations Expr

private AstNode *parse_expr(Parser *parser, InfixPrec prec, PostfixRule rule);

private AstNode *parse_decl(Parser *parser, AstNode *left);

#define parse_expr_simple(parser) \
    parse_expr(parser, PREC_NONE, PRULE_NONE)

#define parse_expr_prule(parser, prule) \
    parse_expr(parser, PREC_NONE, prule)


/////////////////////////////////////
// Prefix Expr

private AstNode *parse_prefix(Parser *parser) {
    Token token = view_token(parser, 1);
    switch(token.type) {
        case TK_IDENT: {
            String name = token.value;
            if (str_eq(name, S("if"))) {
                token = next_token(parser);
                AstNode *cond_expr = parse_expr_simple(parser);
                AstNode *then_expr = parse_expr_prule(parser, PRULE_NO_DECL);

                bool skip_semicolon = then_expr->type == AST_BLOCK ? false : true;

                token = skip_semicolon ? view_token(parser, 2) : view_token(parser, 1);
                name = token.value;

                AstNode *else_expr = NULL;
                if (str_eq(name, S("else"))) {
                    if (skip_semicolon) {
                        token = next_token(parser);
                        assert_token(token, TK_SEMICOLON);
                    }

                    token = next_token(parser);
                    else_expr = parse_expr_simple(parser);
                }

                return make_if(parser, cond_expr, then_expr, else_expr);
            } else if (str_eq(name, S("while"))) {
                token = next_token(parser);
                AstNode *cond_expr = parse_expr_simple(parser);
                AstNode *loop_expr = parse_expr_prule(parser, PRULE_NO_DECL);
                return make_while(parser, cond_expr, loop_expr);
            } else if (str_eq(name, S("func"))) {
                token = next_token(parser);
                AstNode *return_expr = parse_expr_prule(parser, PRULE_NO_DECL | PRULE_NO_CALL);

                AstNode *args_head   = make_list(parser); // type or decl
                AstNode *args_tail   = NULL;

                token = next_token(parser);
                assert_token(token, TK_LPAREN);

                uint32 decl_count = 0;
                uint32 type_count = 0;

                token = view_token(parser, 1);

                while (token.type != TK_RPAREN) {
                    AstNode *type_expr = parse_expr_prule(parser, PRULE_NO_DECL);
                    type_count++;

                    token = view_token(parser, 1);
                    if (token.type == TK_IDENT) {
                        AstNode *decl_expr = parse_decl(parser, type_expr);
                        decl_count++;
                        sll_queue_push(args_head->next, args_tail, decl_expr);
                    } else {
                        sll_queue_push(args_head->next, args_tail, type_expr);
                    }

                    token = view_token(parser, 1);
                    // TODO: we dont have comma yet
                    if (token.type != TK_SEMICOLON) break;
                    else token = next_token(parser);
                }
                token = next_token(parser);
                assert_token(token, TK_RPAREN);

                AstNode *body_expr = NULL;

                token = view_token(parser, 1);
                if (token.type == TK_RBRACE || token.type == TK_SEMICOLON) {
                    return make_func(parser, return_expr, args_head, body_expr);

                }

                if (type_count != decl_count) {
                  print_source_error(parser, token);
                  assert(!"Dont confuse func_prototype with func");
                }

                body_expr = parse_expr_prule(parser, PRULE_NO_DECL);
                return make_func(parser, return_expr, args_head, body_expr);
            } else {
                token = next_token(parser);
                return make_ident(parser, token.value);
            }
        } break;
        case TK_LBRACE: {
            token = next_token(parser);

            AstNode *body_head = make_list(parser);
            AstNode *body_tail = NULL;

            token = view_token(parser, 1);
            while (token.type != TK_RBRACE) {
                AstNode *body_expr = parse_expr_simple(parser);
                sll_queue_push(body_head->next, body_tail, body_expr);


                token = view_token(parser, 0);

                if (token.type == TK_RBRACE) {
                    token = view_token(parser, 1);
                    continue;
                }

                token = view_token(parser, 1);

                if (token.type != TK_SEMICOLON) break;
                else token = next_token(parser);

                token = view_token(parser, 1);
            }

            token = next_token(parser);
            assert_token(token, TK_RBRACE);

            return make_block(parser, body_head);
        } break;
        case TK_NUMBER: {
            token = next_token(parser);
            return make_number(parser, token.value);
        } break;
        default: {
            print_source_error(parser, token);
            assert(!"Unreachable");
        } break;
    }
}

/////////////////////////////////////
// Infix Expr

private AstNode *parse_infix(Parser *parser, AstNode *left, InfixPrec prec) {
    (void)parser;
    (void)prec;
    return left;
}

/////////////////////////////////////
// Postfix Expr

private AstNode *parse_decl(Parser *parser, AstNode *left) {
    AstNode *type_expr = left;

    Token token = view_token(parser, 1);
    if (type_expr->type == AST_IDENT) {
        String name = type_expr->name;
        if (str_eq(name, S("if"))       &&
            str_eq(name, S("while"))    &&
            str_eq(name, S("func"))     &&
            str_eq(name, S("else"))) {
            return left;
        }
    }

    // reject `expr decl` for the case `expr ident expr`
    Token curr = view_token(parser, 1);
    Token next = view_token(parser, 2);
    if (curr.type == TK_IDENT && next.type == TK_IDENT) {
        return left;
    }


    token = next_token(parser);
    AstNode *name_expr = make_ident(parser, token.value);

    token = view_token(parser, 1);
    AstNode *body_expr = NULL;
    if (token.type == TK_EQ) {
        token = next_token(parser);
        body_expr = parse_expr_prule(parser, PRULE_NO_DECL);
    }

    return make_decl(parser, type_expr, name_expr, body_expr);
}

private AstNode *parse_postfix(Parser *parser, AstNode *left, PostfixRule rule) {
    Token token = view_token(parser, 1);
    switch (token.type) {
        case TK_IDENT: {
            if (has_flag(rule, PRULE_NO_DECL)) return left;
            return parse_decl(parser, left);
        } break;
        case TK_LPAREN: {
            if (has_flag(rule, PRULE_NO_CALL)) return left;
            // parse call
            AstNode *name_expr = left;
            token = next_token(parser);

            AstNode *name_head = make_list(parser);
            AstNode *args_head = make_list(parser);
            AstNode *name_tail = NULL;
            AstNode *args_tail = NULL;

            token = view_token(parser, 1);
            while (token.type != TK_RPAREN) {
                token = view_token(parser, 1);
                AstNode *name_expr = NULL;
                if (token.type == TK_DOT) {
                    token = next_token(parser);
                    assert_token(token, TK_DOT);

                    token = next_token(parser);
                    assert_token(token, TK_IDENT);

                    name_expr = make_ident(parser, token.value);
                    sll_queue_push(name_head->next, name_tail, name_expr);

                    token = next_token(parser);
                    assert_token(token, TK_EQ);
                }

                AstNode *args_expr = parse_expr_simple(parser);
                sll_queue_push(args_head->next, args_tail, args_expr);

                token = view_token(parser, 1);
                // TODO: we dont have comma yet
                if (token.type != TK_SEMICOLON) break;
                else token = next_token(parser);
            }

            token = next_token(parser);
            assert_token(token, TK_RPAREN);

            return make_call(parser, name_expr, name_head, args_head);
        } break;
        default: {
        } break;
    }
    return left;
}

/////////////////////////////////////
// Expr

private AstNode *parse_expr(Parser *parser, InfixPrec prec, PostfixRule rule) {
    AstNode *left = NULL;

    left = parse_prefix(parser);
    left = parse_postfix(parser, left, rule);

    while(false) {
        left = parse_infix(parser, left, prec);
        left = parse_postfix(parser, left, rule);
    }

    return left;
}

/////////////////////////////////////
// Public Interface

void parser_init(Parser *parser, Arena *arena, Lexer *lexer) {
    parser->lexer = lexer;
    parser->arena = arena;
    parser->next[1] = lexer_next_token(parser->lexer);
    parser->next[2] = lexer_next_token(parser->lexer);
}

// NOTE: every call to expr will leave at its last token
// Example: TK_IDENT TK_EQ TK_NUMBER
// Before the 1st call to parse_expr the current token is TK_NONE
// After  the 1st call to parse_expr the current token is TK_IDENT
// After  the 2nd call to parse_expr the current token is TK_EQ
// After  the 3rd call to parse_expr the current token is TK_NUMBER

AstNode *parser_run(Parser *parser) {
    AstNode *module = alloc_ast_node(parser);

    AstNode *decl_head = make_list(parser);
    AstNode *decl_tail = NULL;

    Token token = view_token(parser, 1);
    while(token.type != TK_EOF) {
        AstNode *decl_expr = parse_expr_simple(parser);
        if(!decl_expr) break;
        sll_queue_push(decl_head->next, decl_tail, decl_expr);

        token = view_token(parser, 0);

        if (token.type == TK_RBRACE) {
            token = view_token(parser, 1);
            continue;
        }

        token = view_token(parser, 1);

        if (token.type != TK_SEMICOLON) break;
        else token = next_token(parser);

        token = view_token(parser, 1);
    }

    module->type = AST_MODULE;
    module->u.module_expr.decl_list = decl_head;

    return module;
}
