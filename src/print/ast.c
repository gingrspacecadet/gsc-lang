#include "ast.h"

void print_node(AstNode *node, FILE *out) {
    switch (node->type) {
        case AST_FUNC: {
            fputs("func ", out);
            print_node(node->u.func_expr.return_expr, out);
            fputs("(", out);
            print_node(node->u.func_expr.decl_list, out);
            fputs(")", out);
            break;
        }

        case AST_DECL: {
            print_node(node->u.decl_expr.type_expr, out);
            print_node(node->u.decl_expr.name_expr, out);
            print_node(node->u.decl_expr.body_expr, out);
            break;
        }

        default: {
            break;
        }
    }
}