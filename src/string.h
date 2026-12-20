#ifndef STRING_H
#define STRING_H

#include "common.h"
#include "arena.h"

typedef struct String {
    uint8  *ptr;
    uint64  len;
} String;

#define STR_FMT "%.*s"
#define STR_ARG(expr) (int)(expr).len, (expr).ptr

#define S(expr) (String){ .ptr = (uint8 *)(expr), .len = __builtin_strlen(expr) }

bool is_upper(uint8 c);
bool is_lower(uint8 c);

bool char_is_alpha(uint8 c);
bool char_is_num(uint8 c);
bool char_is_whitespace(uint8 c);

bool str_eq(String a, String b);
char *str_to_cstr(Arena *arena, String str);

#endif // STRING_H
