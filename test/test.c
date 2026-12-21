#define TOKEN_TYPE_NAMES
#define AST_TYPE_NAMES
#include "common.h"
#include "list.h"
#include "string.h"
#include "lexer.h"
#include "print/ast.h"

// #include "string.c"
// #include "lexer.c"
// #include "parser.c"

////////////////////////////////////////////////////
// Debug Prints

void print_token(Token token) {
    printf(
        "Token = Type: %-15s, Len: %ld, Source: "STR_FMT"\n",
        token_type_names[token.type].ptr,
        token.value.len,
        STR_ARG(token.value)
    );
}

void print_every_token(Lexer *lexer) {
    Token token = {0};
    while (token.type != TK_EOF) {
        token = lexer_next_token(lexer);
        print_token(token);
    }
}

#define RED     "\x1b[31m"
#define GREEN   "\x1b[32m"
#define BLUE    "\x1b[34m"
#define CYAN    "\x1b[36m"
#define MAGENTA "\x1b[35m"
#define RE      "\x1b[0m"

#define left(n) printf("%*s", (n), "")

#define print_name(node) \
    printf(GREEN"AstNode"RE"(Type: "BLUE STR_FMT RE"\n", STR_ARG(ast_type_names[node->type]));

#define print_item(text, node, depth)  \
    left(depth + 1); printf(RED text RE);  \
    print_ast_n(node, depth + 1)

#define print_close(depth) \
    left(depth); printf(")\n")

void print_ast_n(AstNode *node, uint32 depth) {
    if (!node) {
        printf(MAGENTA"None"RE"\n");
        return;
    };
    switch(node->type) {
        case AST_LIST: {
            print_name(node);
            AstNode* item = NULL;
            sll_for_each(node->next, item) {
                print_item("Item: ", item, depth);
            }
            print_close(depth);
        } break;
        case AST_IF: {
            print_name(node);
            print_item("Cond: ", node->u.if_expr.cond_expr, depth);
            print_item("Then: ", node->u.if_expr.then_expr, depth);
            print_item("Else: ", node->u.if_expr.else_expr, depth);
            print_close(depth);
        } break;
        case AST_WHILE: {
            print_name(node);
            print_item("Cond: ", node->u.while_expr.cond_expr, depth);
            print_item("Loop: ", node->u.while_expr.loop_expr, depth);
            print_close(depth);
        } break;
        case AST_FUNC: {
            print_name(node);
            print_item("Return Type: "    , node->u.func_expr.return_expr, depth);
            print_item("Parameter Decls: ", node->u.func_expr.decl_list, depth);
            print_item("Body: "           , node->u.func_expr.body_expr, depth);
            print_close(depth);
        } break;
        case AST_FUNC_TYPE: {
            print_name(node);
            print_item("Return Type: ", node->u.func_type.return_expr, depth);
            print_item("Types: "      , node->u.func_type.type_list, depth);
            print_close(depth);
        } break;
        case AST_DECL: {
            print_name(node);
            print_item("Type: ", node->u.decl_expr.type_expr, depth);
            print_item("Name: ", node->u.decl_expr.name_expr, depth);
            print_item("Body: ", node->u.decl_expr.body_expr, depth);
            print_close(depth);
        } break;
        case AST_CALL: {
            print_name(node);
            print_item("Callee: "    , node->u.call_expr.name_expr, depth);
            print_item("Arg Name: "  , node->u.call_expr.name_list, depth);
            print_item("Arg Values: ", node->u.call_expr.args_list, depth);
            print_close(depth);
        } break;
        case AST_BLOCK: {
            print_name(node);
            print_item("Body List: ", node->u.block_expr.body_list, depth);
            print_close(depth);
        } break;
        case AST_MODULE: {
            print_name(node);
            print_item("Decl List: ", node->u.module_expr.decl_list, depth);
            print_close(depth);
        } break;
        case AST_IDENT: {
            printf(GREEN"AstNode"RE"(Type: "BLUE STR_FMT RE" ", STR_ARG(ast_type_names[node->type]));
            printf("Name: "CYAN STR_FMT RE")\n", STR_ARG(node->name));
        } break;
        case AST_NUMBER: {
            printf(GREEN"AstNode"RE"(Type: "BLUE STR_FMT RE" ", STR_ARG(ast_type_names[node->type])); 
            printf("Value: "CYAN STR_FMT RE")\n", STR_ARG(node->name));
        } break;
        default: {
            printf(GREEN"AstNode"RE"(Type: "BLUE STR_FMT RE" ", STR_ARG(ast_type_names[node->type])); 
            printf(MAGENTA"not implemented in print_ast yet)"RE"\n");
        } break;
    }
}

#undef left

void print_ast(AstNode *node) {
    print_ast_n(node, 0);
    printf("\n");
}

///////////////////////////////////
// Linux Files

#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>

// just for the feeling
typedef uint64 File;

typedef struct File_Stats {
  uint64 size;
} File_Stats;

bool file_is_zero(File *file) {
  return *file == 0;
}

File file_open(String path, int flags) {
  Arena *a = arena_create();

  File file = {0};
  char *cpath = str_to_cstr(a, path);
  int fd = open(cpath, flags, 0755);
  if(fd != -1) file = fd;

  arena_destroy(a);
  return file;
}

void file_close(File file) {
  if(file_is_zero(&file)) return;
  int fd = file;
  close(fd);
}

uint64 file_read(File file, size_t count, void *data) {
  if(file_is_zero(&file)) return 0;
  int fd = file;
  uint64 bytes_left_to_read = count;
  uint64 bytes_read = 0;
  while(bytes_left_to_read > 0) {
    ssize_t read_result = pread(fd, (uint8 *)data + bytes_read, bytes_left_to_read, bytes_read);
    if(read_result >= 0) {
      bytes_read += read_result;
      bytes_left_to_read -= read_result;
    } else if(errno != EINTR) {
      break;
    }
  }
  return bytes_read;
}

File_Stats file_stat(File file) {
  if(file_is_zero(&file)) return (File_Stats){0};
  File_Stats stats = {0};
  int fd = file;
  struct stat sb = {0};
  int fstat_result = fstat(fd, &sb);
  if(fstat_result != -1) {
    stats.size = sb.st_size;
  }
  return stats;
}

String file_read_to_string(Arena *a, String path) {
  File file = file_open(path, O_RDONLY);
  File_Stats file_stats = file_stat(file);
  uint64 file_size = file_stats.size;
  String result = {0};
  result.ptr = arena_calloc(a, file_size);
  result.len = file_size;
  uint64 file_read_size = file_read(file, file_size, result.ptr);
  if(file_read_size == 0) {
    result.len = 0;
    result.ptr = 0;
  } else if(file_read_size < file_size) {
    result.len = file_read_size;
  }
  file_close(file);
  return result;
}

///////////////////////////////////
// Test 

int32 main() {
    Arena *arena = arena_create();

    Lexer  lexer  = {0};
    Parser parser = {0};

    String path = S("./test/test.gsc");
    String data = file_read_to_string(arena, path);
    Source source = { .path = path, .data = data };

    lexer_init(&lexer, &source);
    // print_every_token(&lexer);

    lexer_init(&lexer, &source);
    parser_init(&parser, arena, &lexer);
    AstNode *ast = parser_run(&parser);

    // print_ast(ast);
    print_node(ast, stdout);

    arena_destroy(arena);

    return 0;
}
